// XG::MapMotion: plays motions on the nodes and materials of a map model.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/Heap.h"

#include "XG/MapMotion.h"

#include <string.h>

#include "Eva/EmMotion.h"
#include "Eva/EmObject.h"
#include "Eva/MaterialManager.h"
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "Eva/SkeletonMotioner.h"
#include "Eva/SkeletonWalk.h"
#include "Game/Battle/FpfMath.h"

namespace XG {

namespace Game {
namespace Battle {
void SetRotationXYZ(Eva::EmMatrix* m, float x, float y, float z);  // 0x1400a85b0
}  // namespace Battle
}  // namespace Game

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmMotion;
using Eva::EmObject;
using Eva::Skeleton;

void sub_140309230(EmMatrix* out, const EmMatrix* matrix);  // inverse of a rigid transform

// Data at an offset from the start of a file.
template <class T>
static inline const T* GetAt(const void* base, size_t offset) {
    return reinterpret_cast<const T*>(static_cast<const char*>(base) + offset);
}

// The record of a motion, as EMO_NODE_HEAD::GetNodeName finds a name.
static inline const Eva::EmMotionInfo* GetMotionInfo(const Eva::EMA_HEADER* header, int index, const unsigned int* table) {
    if (!table) table = GetAt<unsigned int>(header, header->motion_table_offset);
    return GetAt<Eva::EmMotionInfo>(header, table[index]);
}

static inline unsigned char GetMotionKind(const EmMotion* motion) {
    return GetMotionInfo(motion->GetResource(), 0, nullptr)->kind;
}

static inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix r = a;
    return *Game::Battle::PostMultiplyMatrix(&r, &b);
}

static inline __m128 MultiplyRow(const float* row, __m128 b0, __m128 b1, __m128 b2, __m128 b3) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row[0]), b0), _mm_mul_ps(_mm_set1_ps(row[1]), b1)),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row[2]), b2), _mm_mul_ps(_mm_set1_ps(row[3]), b3)));
}

static inline EmMatrix MultiplyRows(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix t = a;
    __m128 b0 = b.r[0], b1 = b.r[1], b2 = b.r[2], b3 = b.r[3];
    for (int i = 0; i < 4; ++i) t.r[i] = MultiplyRow(t.m[i], b0, b1, b2, b3);
    return t;
}

static inline void SetNodeMatrix(Skeleton* skeleton, EmMatrix matrix, int node) {
    skeleton->GetNodeGlobalMatrices()[node] = matrix;
}

static inline EmMatrix Invert(EmMatrix matrix) {
    EmMatrix result;
    sub_140309230(&result, &matrix);
    return result;
}

// The part of a node name after the first underscore, or all of it.
static inline const char* SkipPrefix(const char* name) {
    const char* p = name;
    while (*p && *p != '_') ++p;
    if (!*p) {
        p = name;
    } else {
        ++p;
    }
    return p;
}

MapMotion::MapMotion() : m_motion(nullptr), m_last_motion(nullptr), m_data(nullptr), m_id(0), m_frame(0.0f), m_weight(0.0f) {}

// The bodies of Clear and GetNum. The game calls those from other files and has them in
// place in the functions of this one.
inline void MapMotion::Reset() {
    if (m_motion) m_motion->Uninstantiate();
    if (m_last_motion) m_last_motion->Uninstantiate();
    m_motion = nullptr;
    m_last_motion = nullptr;
    m_data = nullptr;
}

inline int MapMotion::CountMotions() const {
    if (m_motion) return m_motion->GetIdCount();
    if (m_data) return m_data->m_motion_num;
    return 0;
}

void MapMotion::Clear() { Reset(); }

MapMotion::~MapMotion() { Reset(); }

int MapMotion::ApplyMaterial(EmObject* object) const {
    if (m_motion && GetMotionKind(m_motion) == 3) {
        object->AssignMotion(m_motion, static_cast<Eva::EmObjectConfig::MotionMode>(0));
        return 1;
    }
    return 0;
}

int MapMotion::ApplyMaterial(Skeleton* skeleton) const {
    if (m_motion && GetMotionKind(m_motion) == 3) {
        Eva::Model* model = skeleton->GetModel(0);
        if (model) {
            Eva::MaterialManager* materials = model->GetMaterialManager();
            if (materials) {
                Eva::MaterialMotioner motioner(m_motion);
                Eva::SkeletonWalk::WalkMaterials(materials, motioner);
                return 1;
            }
        }
    }
    return 0;
}

int MapMotion::Apply(EmObject* object, const std::vector<short>& nodes) const {
    if (m_motion) {
        if (GetMotionKind(m_motion) != 0) return 0;
        object->AssignMotion(m_motion, static_cast<Eva::EmObjectConfig::MotionMode>(0));
        return 1;
    }
    if (!m_data || m_data->m_motion_num <= m_id) return 0;
    const MapMotionData::Track* track = m_data->GetMotions()[m_id].GetTracks();
    if (!track) return 0;
    const MapMotionData::Node* node = m_data->GetNodes();
    std::vector<short>::const_iterator end = nodes.end();
    for (std::vector<short>::const_iterator it = nodes.begin(); it != end; ++it, ++track, ++node) {
        int index = *it;
        if (index == -1) continue;
        EmMatrix matrix;
        if (!CalcMatrix(track, m_frame, matrix)) continue;
        switch (node->m_flags & 3) {
        case 0: {
            int parent = object->GetNodeList()[index].parent;
            if (parent != -1) {
                EmMatrix base;
                object->GetLocalMatrix(base, parent);
                matrix = MultiplyRows(matrix, base);
            }
        }
        case 1:
            if (node->m_flags & 4) {
                SetLocal(object, matrix, index);
            } else {
                object->SetLocalMatrix(matrix, index);
            }
            break;
        case 2:
            if (node->m_flags & 4) {
                SetGlobal(object, matrix, index);
            } else {
                object->SetGlobalMatrix(matrix, index);
            }
            break;
        }
    }
    return 1;
}

int MapMotion::Apply(Skeleton* skeleton, const std::vector<short>& nodes) const {
    if (m_motion) {
        if (GetMotionKind(m_motion) != 0) return 0;
        Eva::SkeletonMotioner motioner(m_motion);
        Eva::SkeletonWalk::WalkAll(skeleton, motioner);
        skeleton->CalcNodeGlobalTransforms();
        skeleton->CalcNodeGlobalMatrices();
        return 1;
    }
    if (!m_data) return 0;
    const MapMotionData::Track* track = m_data->GetMotions()[m_id].GetTracks();
    if (!track) return 0;
    const MapMotionData::Node* node = m_data->GetNodes();
    std::vector<short>::const_iterator end = nodes.end();
    for (std::vector<short>::const_iterator it = nodes.begin(); it != end; ++it, ++track, ++node) {
        int index = *it;
        if (index == -1) continue;
        EmMatrix matrix;
        if (!CalcMatrix(track, m_frame, matrix)) continue;
        switch (node->m_flags & 3) {
        case 0: {
            int parent = skeleton->GetNodes()[index].parent;
            if (parent != -1) matrix = Multiply(matrix, skeleton->GetNodeGlobalMatrices()[parent]);
        }
        case 1:
            if (node->m_flags & 4) {
                SetGlobal(skeleton, matrix, index);
            } else {
                SetNodeMatrix(skeleton, matrix, index);
            }
            break;
        }
    }
    return 1;
}

void MapMotion::BindNodes(EmObject* object, std::vector<short>& nodes) const {
    if (!m_data) return;
    nodes.resize(m_data->m_node_num, -1);
    if (!object) return;
    const MapMotionData::Node* entry = m_data->GetNodes();
    const Eva::EMO_NODE_HEAD* head = object->GetNodeHead();
    int node = 0;
    int num = m_data->m_node_num;
    int node_num = object->GetNodeCount();
    for (int i = 0; i < num; ++i, ++entry) {
        const char* name = entry->GetName();
        for (; node < node_num; ++node) {
            if (strcmp(SkipPrefix(head->GetNodeName(node, nullptr)), name) == 0) {
                nodes[i] = static_cast<short>(node);
                break;
            }
        }
        if (node == node_num) node = 0;
    }
}

void MapMotion::BindNodes(Skeleton* skeleton, std::vector<short>& nodes) const {
    if (!m_data) return;
    nodes.resize(m_data->m_node_num, -1);
    if (!skeleton) return;
    const MapMotionData::Node* entry = m_data->GetNodes();
    int node = 0;
    int num = m_data->m_node_num;
    int node_num = skeleton->GetNodeNum();
    for (int i = 0; i < num; ++i, ++entry) {
        const char* name = entry->GetName();
        for (; node < node_num; ++node) {
            if (strcmp(SkipPrefix(skeleton->GetNodeName(node)), name) == 0) {
                nodes[i] = static_cast<short>(node);
                break;
            }
        }
        if (node == node_num) node = 0;
    }
}

void MapMotion::Calculate(float weight) {
    m_weight = weight;
    if (!m_motion) return;
    if (weight >= 1.0f) {
        m_motion->Calculate(static_cast<Eva::EmMotionConfig::CalcFlag>(0));
        if (m_last_motion) {
            m_last_motion->Uninstantiate();
            m_last_motion = nullptr;
        }
    } else if (weight > 0.0f) {
        if (!m_last_motion) {
            m_last_motion = EmMotion::Instantiate(nullptr, -1, nullptr, static_cast<Eva::EMA_MOTIONTYPE>(-1));
            m_last_motion->Create(m_motion->GetResource());
        }
        m_last_motion->SetId(m_motion->GetId());
        m_last_motion->SetFixFrame(m_motion->GetFixFrame());
        m_last_motion->Calculate(static_cast<Eva::EmMotionConfig::CalcFlag>(0));
        m_motion->Merge(m_last_motion, weight, 0);
    } else if (m_last_motion) {
        m_last_motion->Uninstantiate();
        m_last_motion = nullptr;
    }
}

int MapMotion::CalcMatrix(const MapMotionData::Track* track, float frame, EmMatrix& matrix) const {
    const MapMotionData::Curve* curves = track->GetCurves();
    if (!curves) return 0;
    switch (track->m_flags & 3) {
    case 0: {
        float x = CalcValue(&curves[3], frame) * 0.017453292f;
        float y = CalcValue(&curves[4], frame) * 0.017453292f;
        float z = CalcValue(&curves[5], frame) * 0.017453292f;
        Game::Battle::SetRotationXYZ(&matrix, x, y, z);
        matrix.m[3][0] = CalcValue(&curves[0], frame);
        matrix.m[3][1] = CalcValue(&curves[1], frame);
        matrix.m[3][2] = CalcValue(&curves[2], frame);
        break;
    }
    case 1:
        matrix = EmMathConst::mIdentity;
        matrix.m[3][0] = CalcValue(&curves[0], frame);
        matrix.m[3][1] = CalcValue(&curves[1], frame);
        matrix.m[3][2] = CalcValue(&curves[2], frame);
        break;
    case 2: {
        float x = CalcValue(&curves[0], frame) * 0.017453292f;
        float y = CalcValue(&curves[1], frame) * 0.017453292f;
        float z = CalcValue(&curves[2], frame) * 0.017453292f;
        Game::Battle::SetRotationXYZ(&matrix, x, y, z);
        break;
    }
    default:
        return 0;
    }
    return 1;
}

int MapMotion::GetNum() const { return CountMotions(); }

float MapMotion::GetFrameCount(int id) const {
    if (id >= 0 && id < CountMotions()) {
        if (m_motion) {
            float count;
            if (id != m_motion->GetId()) {
                int old_id = m_motion->GetId();
                unsigned int old_frame = m_motion->GetFixFrame();
                m_motion->SetId(id);
                count = m_motion->GetFltFrameCount();
                m_motion->SetId(old_id);
                m_motion->SetFixFrame(old_frame);
            } else {
                count = m_motion->GetFltFrameCount();
            }
            return count;
        }
        if (m_data) return m_data->GetMotions()[id].m_frame_num;
    }
    return 0.0f;
}

// GetFrameCount of the current motion, in place.
float MapMotion::GetFrameCount() const {
    int id = m_id;
    if (id >= 0 && id < CountMotions()) {
        if (m_motion) {
            float count;
            if (id != m_motion->GetId()) {
                int old_id = m_motion->GetId();
                unsigned int old_frame = m_motion->GetFixFrame();
                m_motion->SetId(id);
                count = m_motion->GetFltFrameCount();
                m_motion->SetId(old_id);
                m_motion->SetFixFrame(old_frame);
            } else {
                count = m_motion->GetFltFrameCount();
            }
            return count;
        }
        if (m_data) return m_data->GetMotions()[id].m_frame_num;
    }
    return 0.0f;
}

int MapMotion::GetKind() const {
    if (m_motion) return GetMotionKind(m_motion);
    return m_data ? 0 : -1;
}

float MapMotion::CalcValue(const MapMotionData::Curve* curve, float frame) const {
    if (curve->m_key_num == 0) return 0.0f;
    const MapMotionData::Key* key = curve->GetKeys();
    float value = key->m_value;
    float time = 0.0f;
    for (const MapMotionData::Key* end = key + curve->m_key_num; key != end; ++key) {
        if (key->m_frame == frame) return key->m_value;
        if (key->m_frame > frame) {
            float t = (frame - time) / (key->m_frame - time);
            switch (curve->m_flags & 3) {
            case 1:
                return (key->m_value - value) * t + value;
            case 2: {
                float t2 = t * t;
                float t3 = 2.0f * t * t2;
                t2 *= 3.0f;
                return (t2 - t3) * key->m_value + (t3 - t2 + 1.0f) * value;
            }
            }
            break;
        }
        value = key->m_value;
        time = key->m_frame;
    }
    return value;
}

void MapMotion::SetGlobal(EmObject* object, const EmMatrix& matrix, int node) const {
    EmMatrix old, inverse;
    object->GetGlobalMatrix(old, node);
    sub_140309230(&inverse, &old);
    EmMatrix delta = Multiply(inverse, matrix);
    object->SetGlobalMatrix(matrix, node);
    int child = object->GetNodeList()[node].child;
    if (child > node) MoveNodes(object, delta, child);
}

void MapMotion::SetLocal(EmObject* object, const EmMatrix& matrix, int node) const {
    EmMatrix old, inverse;
    object->GetLocalMatrix(old, node);
    sub_140309230(&inverse, &old);
    EmMatrix delta = Multiply(inverse, matrix);
    object->SetLocalMatrix(matrix, node);
    int child = object->GetNodeList()[node].child;
    if (child > node) MoveNodes(object, delta, child);
}

void MapMotion::SetGlobal(Skeleton* skeleton, const EmMatrix& matrix, int node) const {
    EmMatrix inverse = Invert(skeleton->GetNodeGlobalMatrices()[node]);
    EmMatrix delta = Multiply(inverse, matrix);
    skeleton->GetNodeGlobalMatrices()[node] = matrix;
    int child = skeleton->GetNodes()[node].child;
    if (child > node) MoveNodes(skeleton, delta, child);
}

void MapMotion::MoveNodes(EmObject* object, const EmMatrix& matrix, int node) const {
    int last;
    do {
        last = node;
        EmMatrix local;
        object->GetLocalMatrix(local, node);
        local = Multiply(local, matrix);
        object->SetLocalMatrix(local, node);
        const Eva::EMO_NODE& entry = object->GetNodeList()[node];
        if (entry.child > node) MoveNodes(object, matrix, entry.child);
        node = entry.sibling;
    } while (node > last);
}

void MapMotion::MoveNodes(Skeleton* skeleton, const EmMatrix& matrix, int node) const {
    int last;
    do {
        last = node;
        EmMatrix global = Multiply(skeleton->GetNodeGlobalMatrices()[node], matrix);
        skeleton->GetNodeGlobalMatrices()[node] = global;
        const Eva::Node& entry = skeleton->GetNodes()[node];
        if (entry.child > node) MoveNodes(skeleton, matrix, entry.child);
        node = entry.sibling;
    } while (node > last);
}

void MapMotion::SetMotion(EmMotion* motion) {
    Reset();
    m_motion = motion;
}

void MapMotion::SetData(const MapMotionData* data) {
    Reset();
    m_data = data;
}

void MapMotion::SetFrame(float frame) {
    m_frame = frame;
    if (m_motion) m_motion->SetFltFrame(frame);
}

void MapMotion::SetId(int id) {
    m_id = id;
    if (m_motion) m_motion->SetId(id);
}

int MapMotion::Apply(std::vector<EmObject*> objects, const std::vector<std::vector<short>>& nodes) const {
    if (objects.size() == 1) return Apply(objects[0], nodes[0]);
    std::vector<EmObject*>::iterator end = objects.end();
    if (m_motion) {
        if (GetMotionKind(m_motion) == 0) {
            for (std::vector<EmObject*>::iterator it = objects.begin(); it != end; ++it) {
                (*it)->AssignMotion(m_motion, static_cast<Eva::EmObjectConfig::MotionMode>(0));
            }
            return 1;
        }
    } else if (m_data) {
        const MapMotionData::Track* track = m_data->GetMotions()[m_id].GetTracks();
        if (!track) return 0;
        const MapMotionData::Node* node = m_data->GetNodes();
        int num = m_data->m_node_num;
        for (int i = 0; i < num; ++i, ++track, ++node) {
            EmMatrix matrix;
            if (!CalcMatrix(track, m_frame, matrix)) continue;
            std::vector<std::vector<short>>::const_iterator list = nodes.begin();
            switch (node->m_flags & 3) {
            case 0:
                for (std::vector<EmObject*>::iterator it = objects.begin(); it != end; ++it, ++list) {
                    int index = (*list)[i];
                    if (index == -1) continue;
                    int parent = (*it)->GetNodeList()[index].parent;
                    EmMatrix result;
                    if (parent != -1) {
                        EmMatrix base;
                        (*it)->GetLocalMatrix(base, parent);
                        result = MultiplyRows(matrix, base);
                    } else {
                        result = matrix;
                    }
                    if (node->m_flags & 4) {
                        SetLocal(*it, result, index);
                    } else {
                        (*it)->SetLocalMatrix(result, index);
                    }
                }
                break;
            case 1:
                for (std::vector<EmObject*>::iterator it = objects.begin(); it != end; ++it, ++list) {
                    int index = (*list)[i];
                    if (index == -1) continue;
                    if (node->m_flags & 4) {
                        SetLocal(*it, matrix, index);
                    } else {
                        (*it)->SetLocalMatrix(matrix, index);
                    }
                }
                break;
            case 2:
                for (std::vector<EmObject*>::iterator it = objects.begin(); it != end; ++it, ++list) {
                    int index = (*list)[i];
                    if (index == -1) continue;
                    if (node->m_flags & 4) {
                        SetGlobal(*it, matrix, index);
                    } else {
                        (*it)->SetGlobalMatrix(matrix, index);
                    }
                }
                break;
            }
        }
        return 1;
    }
    return 0;
}

int MapMotion::Apply(std::vector<Skeleton*> skeletons, const std::vector<std::vector<short>>& nodes) const {
    if (skeletons.size() == 1) return Apply(skeletons[0], nodes[0]);
    std::vector<Skeleton*>::iterator end = skeletons.end();
    if (m_motion) {
        if (GetMotionKind(m_motion) == 0) {
            Eva::SkeletonMotioner motioner(m_motion);
            for (std::vector<Skeleton*>::iterator it = skeletons.begin(); it != end; ++it) {
                Eva::SkeletonWalk::WalkAll(*it, motioner);
                (*it)->CalcNodeGlobalTransforms();
                (*it)->CalcNodeGlobalMatrices();
            }
            return 1;
        }
    } else if (m_data) {
        const MapMotionData::Track* track = m_data->GetMotions()[m_id].GetTracks();
        if (!track) return 0;
        const MapMotionData::Node* node = m_data->GetNodes();
        int num = m_data->m_node_num;
        for (int i = 0; i < num; ++i, ++track, ++node) {
            EmMatrix matrix;
            if (!CalcMatrix(track, m_frame, matrix)) continue;
            std::vector<std::vector<short>>::const_iterator list = nodes.begin();
            switch (node->m_flags & 3) {
            case 0:
                for (std::vector<Skeleton*>::iterator it = skeletons.begin(); it != end; ++it, ++list) {
                    int index = (*list)[i];
                    if (index == -1) continue;
                    int parent = (*it)->GetNodes()[index].parent;
                    EmMatrix result = parent != -1 ? Multiply(matrix, (*it)->GetNodeGlobalMatrices()[parent]) : matrix;
                    if (node->m_flags & 4) {
                        SetGlobal(*it, result, index);
                    } else {
                        SetNodeMatrix(*it, result, index);
                    }
                }
                break;
            case 1:
                for (std::vector<Skeleton*>::iterator it = skeletons.begin(); it != end; ++it, ++list) {
                    int index = (*list)[i];
                    if (index == -1) continue;
                    if (node->m_flags & 4) {
                        SetGlobal(*it, matrix, index);
                    } else {
                        SetNodeMatrix(*it, matrix, index);
                    }
                }
                break;
            }
        }
        return 1;
    }
    return 0;
}

}  // namespace XG
