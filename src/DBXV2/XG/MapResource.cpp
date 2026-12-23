// The shared resources of a map.
#include "XG/MapResource.h"

#include <intrin.h>
#include <string.h>

#include <cmath>

#include "Eva/EmMaterialContainer.h"
#include "Eva/EmModel.h"
#include "Eva/EmMotion.h"
#include "Eva/EmObject.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmFileSystem.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelMeshGroup.h"
#include "Eva/Skeleton.h"
#include "GE/Resource.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {

using Eva::EmMatrix;
using Eva::EmVector;

extern int g_1415877c8;         // set while the map files are owned by someone else
extern Monitor g_141587838;     // guards the lists of draw buffers

void MapResource::Unload() {
    if (m_file) {
        delete m_file;
        m_file = nullptr;
    }
    m_data = nullptr;
}

void MapResource::RemoveRef() {
    if (--m_ref_num < 0) delete this;
}

MapMaterialResource::MapMaterialResource(MapFile* file) : MapResource(file), m_materials(nullptr) {
    if (!HasData()) return;
    m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_materials->Create(static_cast<const Eva::EMM_HEADER*>(m_data), GetPath());
}

MapMaterialResource::~MapMaterialResource() {
    if (!g_1415877c8 && m_materials) m_materials->Uninstantiate();
}

int MapMaterialResource::Update() {
    if (m_materials) return 1;
    if (!HasData()) return 0;
    m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_materials->Create(static_cast<const Eva::EMM_HEADER*>(m_data), GetPath());
    return 1;
}

MapMaterialResource::MapMaterialResource(const void* data) : MapResource(data) {
    m_materials = Eva::EmMaterialContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_materials->Create(static_cast<const Eva::EMM_HEADER*>(m_data), GetPath());
}

MapModelNode::MapModelNode(MapFile* file) : MapResource(file) {
    m_object = nullptr;
    m_skeleton = nullptr;
    m_crc = 0;
    m_has_bones = 0;
    m_draw_nums[0] = 0;
    m_draw_nums[1] = 0;
    m_draws[0].m_position = Draws::Position();
    m_draws[1].m_position = Draws::Position();
}

MapModelNode::MapModelNode(const void* data) : MapResource(data) {
    m_object = Eva::EmObject::Instantiate(nullptr, -1, nullptr, static_cast<const Eva::EMO_HEADER*>(data), 0, 0);
    m_skeleton = nullptr;
    m_crc = 0;
    m_has_bones = HasBones(m_object);
    m_draw_nums[0] = 0;
    m_draw_nums[1] = 0;
    m_draws[0].m_position = Draws::Position();
    m_draws[1].m_position = Draws::Position();
    CalcBounds(m_object, 1.0f, nullptr);
}

MapModelNode::~MapModelNode() {
    if (!g_1415877c8) {
        if (m_object) m_object->Uninstantiate();
        delete m_skeleton;
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 2; ++j) {
                for (DrawBuffer& entry : m_draws[i].m_lists[j]) entry.m_buffer->Release();
            }
        }
    }
}

Eva::EmObject* MapModelNode::CreateObject() const {
    return Eva::EmObject::Instantiate(nullptr, -1, nullptr, static_cast<const Eva::EMO_HEADER*>(m_data), 0, 0);
}

// A copy of the skeleton with copies of its models.
Eva::Skeleton* MapModelNode::CreateSkeleton() const {
    Eva::Skeleton* skeleton = Eva::DuplicateSkeleton(m_skeleton, 0);
    unsigned int num = m_skeleton->GetModelNum();
    for (unsigned int i = 0; i < num; ++i) {
        skeleton->RegisterModel(Eva::DuplicateModel(m_skeleton->GetModel(i)), i, 1);
    }
    return skeleton;
}

std::string MapModelNode::StripName(const std::string& name) {
    std::string result = name;
    int pos = static_cast<int>(result.find('_'));
    if (pos != -1) {
        result = result.substr(pos + 1, result.size() - pos - 1);
        pos = static_cast<int>(result.find('_'));
        if (pos >= 1) result = result.substr(0, pos);
    }
    return result;
}

static inline EmVector Transform(const EmVector& point, const EmMatrix& matrix) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.y), matrix.r[1]),
                                                _mm_mul_ps(_mm_set1_ps(point.x), matrix.r[0])),
                                     _mm_mul_ps(_mm_set1_ps(point.z), matrix.r[2])),
                          matrix.r[3]);
    return result;
}

// An offset of 0 is an empty slot.
static inline const Eva::EMG_HEADER* GetModel(const Eva::EMO_MODEL_GROUP* group, int index) {
    unsigned int offset = group->model_offset[index];
    const Eva::EMG_HEADER* model =
        reinterpret_cast<const Eva::EMG_HEADER*>(reinterpret_cast<const char*>(group) + offset);
    if (!offset) return nullptr;
    return model;
}

static inline const Eva::EMG_MESH* GetMesh(const Eva::EMG_MESH_GROUP* group, const unsigned int* table, int index) {
    if (!table) {
        table = reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(group) + group->mesh_offset);
    }
    return reinterpret_cast<const Eva::EMG_MESH*>(reinterpret_cast<const char*>(group) + table[index]);
}

static inline float LengthSquared(const EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
static inline float Length(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

// The sphere at the head of the bounds of a mesh group.
static inline const float* GetSphere(const Eva::EMG_MESH_GROUP* group) {
    return reinterpret_cast<const float*>(&group->info);
}

float MapModelNode::CalcBounds(Eva::EmObject* object, float margin, EmVector* center) {
    if (!object) return 0.0f;
    unsigned int skinned = object->GetNodeHead()->palette_offset;
    EmVector low(1000000.0f, 1000000.0f, 1000000.0f, 0.0f);
    EmVector high(-1000000.0f, -1000000.0f, -1000000.0f, 0.0f);
    int count = object->GetNodeHead()->node_count;
    const Eva::EMO_NODE* node = object->GetNodeList();
    const Eva::EMO_HEADER* header = object->GetResource();
    const Eva::EMO_MODEL_GROUP_HEAD* groups = reinterpret_cast<const Eva::EMO_MODEL_GROUP_HEAD*>(
        reinterpret_cast<const char*>(header) + header->model_group_offset);
    EmVector position;
    EmVector size(margin, margin, margin, 0.0f);
    for (int i = 0; i < count; ++i, ++node) {
        short geometry = node->unk06;
        if (geometry >= 0 && static_cast<short>(node->flags) >= 0) {
            if (skinned) {
                object->GetLocalPosition(position, i);
                low.v = _mm_min_ps(low.v, _mm_sub_ps(position.v, size.v));
                high.v = _mm_max_ps(high.v, _mm_add_ps(position.v, size.v));
            } else {
                const Eva::EMO_MODEL_GROUP* group = groups->GetGroup(geometry);
                int model_num = group->model_count;
                EmMatrix matrix;
                object->GetLocalMatrix(matrix, i);
                for (int j = 0; j < model_num; ++j) {
                    const Eva::EMG_HEADER* model = GetModel(group, j);
                    int mesh_num = model->mesh_group_count;
                    for (int k = 0; k < mesh_num; ++k) {
                        const float* sphere = GetSphere(model->GetMeshGroup(k));
                        EmVector local;
                        local.v = _mm_loadu_ps(sphere);
                        EmVector world = Transform(local, matrix);
                        size = EmVector(sphere[3], sphere[3], sphere[3], 0.0f);
                        low.v = _mm_min_ps(low.v, _mm_sub_ps(world.v, size.v));
                        high.v = _mm_max_ps(high.v, _mm_add_ps(world.v, size.v));
                    }
                }
            }
        }
    }
    EmVector middle;
    middle.v = _mm_mul_ps(_mm_add_ps(high.v, low.v), _mm_set1_ps(0.5f));
    float result = 0.0f;
    float bounding_radius = 0.0f;
    EmVector bounding;
    object->GetBoundingLocalPosition(bounding);
    node = object->GetNodeList();
    if (skinned) {
        for (int i = 0; i < count; ++i, ++node) {
            if (node->unk06 < 0 || static_cast<short>(node->flags) < 0) continue;
            object->GetLocalPosition(position, i);
            float distance = LengthSquared(middle - position);
            result = distance > result ? distance : result;
            distance = LengthSquared(bounding - position);
            bounding_radius = distance > bounding_radius ? distance : bounding_radius;
        }
        object->SetBoundingRadius(sqrtf(bounding_radius) + margin);
        result = sqrtf(result) + margin;
    } else {
        for (int i = 0; i < count; ++i, ++node) {
            if (node->unk06 < 0 || static_cast<short>(node->flags) < 0) continue;
            EmMatrix matrix;
            object->GetLocalMatrix(matrix, i);
            const Eva::EMO_MODEL_GROUP* group = groups->GetGroup(node->unk06);
            int model_num = group->model_count;
            for (int j = 0; j < model_num; ++j) {
                const Eva::EMG_HEADER* model = GetModel(group, j);
                int mesh_num = model->mesh_group_count;
                for (int k = 0; k < mesh_num; ++k) {
                    const float* sphere = GetSphere(model->GetMeshGroup(k));
                    EmVector local;
                    local.v = _mm_loadu_ps(sphere);
                    EmVector world = Transform(local, matrix);
                    float distance = Length(middle - world) + sphere[3];
                    result = distance > result ? distance : result;
                    distance = Length(bounding - world) + sphere[3];
                    bounding_radius = distance > bounding_radius ? distance : bounding_radius;
                }
            }
        }
        object->SetBoundingRadius(bounding_radius);
    }
    if (center) {
        EmMatrix base;
        object->GetBaseMatrix(base);
        _mm_storeu_ps(&center->x,
                      _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(middle.x), base.r[0]),
                                                       _mm_mul_ps(_mm_set1_ps(middle.y), base.r[1])),
                                            _mm_mul_ps(_mm_set1_ps(middle.z), base.r[2])),
                                 base.r[3]));
    }
    return result;
}

// The next free buffer of a pass, filled with the given matrices.
GE::VertexBuffer* MapModelNode::GetDrawBuffer(unsigned int num, const void* data, unsigned int pass) {
    if (!num) num = m_draw_nums[pass];
    GE::VertexBufferCreationDesc desc;
    desc.usage = 0x10000;
    desc.stride = sizeof(EmMatrix);
    desc.data = data;
    unsigned int next = _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_draws[pass].m_position.m_next));
    unsigned int index = next - 1;
    std::vector<DrawBuffer>& list = m_draws[pass].m_lists[m_draws[pass].m_position.m_list];
    DrawBuffer* entries = list.data();
    if (list.size() > index) {
        if (entries[index].m_num < num) {
            if (entries[index].m_buffer) entries[index].m_buffer->Release();
            entries[index].m_num = num;
            desc.size = num * sizeof(EmMatrix);
            GE::CreateVertexBuffer(desc, &entries[index].m_buffer, nullptr);
        } else if (data) {
            void* memory;
            if (entries[index].m_buffer->Map(&memory, 0) == kErrorCode_Success) {
                memcpy(memory, data, num * sizeof(EmMatrix));
                entries[index].m_buffer->Unmap();
            }
        }
        return entries[index].m_buffer;
    }
    DrawBuffer entry;
    entry.m_buffer = nullptr;
    entry.m_num = num;
    desc.size = num * sizeof(EmMatrix);
    GE::CreateVertexBuffer(desc, &entry.m_buffer, nullptr);
    GE::VertexBuffer* buffer = entry.m_buffer;
    MonitorLock lock(g_141587838);
    if (list.size() <= index) list.resize(next);
    list[index] = entry;
    return buffer;
}

// Collects the geometry of a skeleton by the node below the root that it belongs to.
void MapModelNode::FindParts(std::vector<Part>* parts, const Eva::Skeleton* skeleton) {
    const Eva::Model* model = skeleton->GetModel(0);
    int group_num = model->GetGeometryGroupNum();
    int base = skeleton->GetBaseNodeIndex() >= 0 ? skeleton->GetBaseNodeIndex() : 0;
    int root = skeleton->GetNodes()[base].child;
    if (root != -1 && skeleton->GetNodes()[root].sibling != -1) root = base;
    for (int i = 0; i < group_num; ++i) {
        const Eva::ModelGeometryGroup* group = model->GetGeometryGroup(i);
        if (!group) continue;
        int geometry_num = group->GetGeometryNum();
        for (int j = 0; j < geometry_num; ++j) {
            int node = group->GetGeometry(j)->GetNodeIndex();
            Geometry geometry;
            geometry.m_group = i;
            geometry.m_node = node;
            for (;;) {
                const Eva::Node& entry = skeleton->GetNodes()[node];
                if (entry.parent == root || node == root) break;
                node = entry.parent;
            }
            int k = 0;
            for (; k < static_cast<int>(parts->size()); ++k) {
                if ((*parts)[k].m_node == node) {
                    (*parts)[k].m_geometry.push_back(geometry);
                    break;
                }
            }
            if (k == static_cast<int>(parts->size())) {
                Part part;
                part.m_name = StripName(skeleton->GetNodeName(node));
                part.m_node = node;
                part.m_geometry.push_back(geometry);
                parts->push_back(part);
            }
        }
    }
}

inline void MapModelNode::AddGeometry(std::vector<Geometry>* list, const Eva::EmObject* object, int node,
                                      int siblings) {
    const Eva::EMO_NODE& entry = object->GetNodeList()[node];
    if (entry.unk06 >= 0) {
        Geometry geometry;
        geometry.m_group = entry.unk06;
        geometry.m_node = node;
        list->push_back(geometry);
    }
    if (entry.child != -1) AddGeometry(list, object, entry.child, 1);
    if (siblings && entry.sibling != -1) AddGeometry(list, object, entry.sibling, 1);
}

const char* MapModelNode::GetNodeName(int index) const {
    if (m_object) {
        const Eva::EMO_NODE_HEAD* head = m_object->GetNodeHead();
        if (head) {
            return reinterpret_cast<const char*>(head) + head->GetNodeNameTable()[index];
        }
        return nullptr;
    }
    return m_skeleton->GetNodeName(index);
}

int MapModelNode::HasBones(const Eva::EmObject* object) const {
    const Eva::EMO_HEADER* header = object->GetResource();
    const Eva::EMO_MODEL_GROUP_HEAD* groups = reinterpret_cast<const Eva::EMO_MODEL_GROUP_HEAD*>(
        reinterpret_cast<const char*>(header) + header->model_group_offset);
    int group_num = groups->count;
    for (int i = 0; i < group_num; ++i) {
        const Eva::EMO_MODEL_GROUP* group = groups->GetGroup(i);
        int model_num = group->model_count;
        for (int j = 0; j < model_num; ++j) {
            const Eva::EMG_HEADER* model = GetModel(group, j);
            int mesh_group_num = model->mesh_group_count;
            for (int k = 0; k < mesh_group_num; ++k) {
                const Eva::EMG_MESH_GROUP* mesh_group = model->GetMeshGroup(k);
                for (int m = 0; m < mesh_group->mesh_count; ++m) {
                    if (GetMesh(mesh_group, nullptr, m)->bone_count >= 1) return 1;
                }
            }
        }
    }
    return 0;
}

static inline int HasBones(const Eva::Skeleton* skeleton) {
    const Eva::Model* model = skeleton->GetModel(0);
    int group_num = model->GetGeometryGroupNum();
    for (int i = 0; i < group_num; ++i) {
        const Eva::ModelGeometryGroup* group = model->GetGeometryGroup(i);
        if (!group) continue;
        int geometry_num = group->GetGeometryNum();
        for (int j = 0; j < geometry_num; ++j) {
            const Eva::ModelGeometry* geometry = group->GetGeometry(j);
            geometry->GetCore();
            int mesh_group_num = geometry->GetMeshGroupNum();
            for (int k = 0; k < mesh_group_num; ++k) {
                const Eva::ModelMeshGroup* mesh_group = geometry->GetMeshGroup(k);
                int mesh_num = mesh_group->GetMeshNum();
                for (int m = 0; m < mesh_num; ++m) {
                    if (static_cast<int>(mesh_group->GetMesh(m)->GetNodeNum()) >= 1) return 1;
                }
            }
        }
    }
    return 0;
}

int MapModelNode::Update() {
    if (m_object || m_skeleton) return 1;
    if (!HasData()) return 0;
    std::string extension = GetPath();
    extension = extension.substr(extension.rfind('.') + 1);
    if (_stricmp(extension.c_str(), "emo") == 0) {
        m_object = Eva::EmObject::Instantiate(nullptr, -1, nullptr, static_cast<const Eva::EMO_HEADER*>(m_data), 0, 0);
        int node = m_object->GetNodeList()[m_object->GetBaseNodeIndex()].child;
        if (node != -1 && m_object->GetNodeList()[node].sibling == -1) node = m_object->GetNodeList()[node].child;
        while (node != -1) {
            const Eva::EMO_NODE& entry = m_object->GetNodeList()[node];
            Part part;
            part.m_name = StripName(m_object->GetNodeHead()->GetNodeName(node, nullptr));
            part.m_node = node;
            part.m_geometry.clear();
            AddGeometry(&part.m_geometry, m_object, node, 0);
            m_parts.push_back(part);
            node = entry.sibling;
        }
        m_has_bones = HasBones(m_object);
        CalcBounds(m_object, 1.0f, nullptr);
    } else {
        m_crc = Eva::IEmFileSystem::CalcCRC(GetPath(), static_cast<int>(strlen(GetPath())));
        m_skeleton = Eva::CreateSkeleton(static_cast<const Eva::ESK_HEADER*>(m_data), m_crc);
        Unload();
        FindParts(&m_parts, m_skeleton);
        m_has_bones = XG::HasBones(m_skeleton);
    }
    return 1;
}

void MapModelNode::ClearDraws() {
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            std::vector<DrawBuffer>& list = m_draws[i].m_lists[j];
            for (auto end = list.end(), entry = list.begin(); entry != end; ++entry) entry->m_buffer->Release();
            list = std::vector<DrawBuffer>();
        }
        m_draws[i].m_position = Draws::Position();
    }
}

int MapModelNode::FindNode(const char* name) const {
    if (m_object) {
        const Eva::EMO_NODE_HEAD* head = m_object->GetNodeHead();
        if (head) {
            const unsigned int* table = head->GetNodeNameTable();
            std::string node_name;
            int count = head->node_count;
            for (int i = 0; i < count; ++i) {
                node_name = StripName(head->GetNodeName(i, table));
                if (node_name == name) return i;
            }
        }
    } else {
        std::string node_name;
        int count = m_skeleton->GetNodeNum();
        for (int i = 0; i < count; ++i) {
            node_name = StripName(m_skeleton->GetNodeName(i));
            if (node_name == name) return i;
        }
    }
    return -1;
}

void MapModelNode::SetMatrix(Eva::EmObject* object, const EmMatrix& matrix) {
    if (object) object->SetBaseMatrix(matrix);
}

void MapModelNode::SwapDraws() {
    for (int i = 0; i < 2; ++i) {
        m_draws[i].m_position.m_list = 1 - m_draws[i].m_position.m_list;
        m_draws[i].m_position.m_next = 0;
    }
}

MapMotionResource::MapMotionResource(MapFile* file) : MapResource(file), m_motion(nullptr) {
    if (!HasData()) return;
    m_motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
    m_motion->Create(static_cast<const Eva::EMA_HEADER*>(m_data));
}

MapMotionResource::~MapMotionResource() {
    if (!g_1415877c8 && m_motion) m_motion->Uninstantiate();
}

int MapMotionResource::Update() {
    if (m_motion) return 1;
    if (!HasData()) return 0;
    m_motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
    m_motion->Create(static_cast<const Eva::EMA_HEADER*>(m_data));
    return 1;
}

MapMotionResource::MapMotionResource(const void* data) : MapResource(data) {
    m_motion = Eva::EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
    m_motion->Create(static_cast<const Eva::EMA_HEADER*>(m_data));
}

MapTextureResource::MapTextureResource(const char* path, int option) {
    m_textures = nullptr;
    m_option = option;
    m_resource.Request(path, 0, 0x80);
    if (m_textures) return;
    m_resource.Update();
    if (m_resource.m_state == 0 || m_resource.m_state == 3) m_textures = m_resource.m_texture;
}

MapTextureResource::MapTextureResource(const void* data, int option) : MapResource(data) {
    m_textures = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    m_option = option;
    if (m_textures) m_textures->Create(m_data, 0, option);
}

MapDataResource::MapDataResource(MapFile* file) : MapResource(file) {
    m_content = nullptr;
    if (HasData()) m_content = m_data;
}

MapTextureResource::~MapTextureResource() {
    if (!g_1415877c8) {
        m_resource.Release();
        m_textures = nullptr;
    }
}

int MapTextureResource::Update() {
    if (m_textures) return 1;
    m_resource.Update();
    if (m_resource.m_state == 0 || m_resource.m_state == 3) m_textures = m_resource.m_texture;
    return 0;
}

int MapDataResource::Update() {
    if (!m_content) {
        if (!HasData()) return 0;
        m_content = m_data;
    }
    return 1;
}

}  // namespace XG
