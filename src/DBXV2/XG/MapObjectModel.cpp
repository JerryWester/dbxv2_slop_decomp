// XG::MapObjectModel: one model of a map object, built of EmObjects or of skeletons.
#include "XG/MapObject.h"

#include <algorithm>

#include "XG/Heap.h"
#include "XG/MapShadow.h"
#include "XG/MapWorld.h"
#include "Game/Common/CharaAttachPhysics.h"

// Last: a Windows macro in it breaks Job/Helper.h.
#include "Eva/EmDrawContext.h"
#include "Eva/EmObject.h"
#include "Eva/Skeleton.h"

__declspec(dllimport) void* operator new(size_t size, const char* name, int line, const char* file);
#define MAP_NEW new (nullptr, -1, nullptr)

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*);  // 0x1400bcc50
}

namespace XG {
namespace Game {
namespace Battle {
struct FpfAttachment;
void SetAttachmentMatrix(FpfAttachment* attachment, const Eva::EmMatrix* matrix);  // 0x140354e00
}  // namespace Battle
}  // namespace Game

using Eva::EmMatrix;

// What the renderers of a skeleton take. The two renderers differ in the use of `instance`.
struct MapSkeletonDraw {
    Eva::EmDrawContext* context;
    void* instance;
    EmMatrix matrix;
};

// Bodies that are not part of this unit; the names carry the address.
void sub_140096320(EmMatrix* out, const EmMatrix* matrix);  // general inverse
void sub_14027b100(Eva::Skeleton* skeleton, const MapSkeletonDraw* draw);
void sub_140317070(Eva::Skeleton* skeleton, const MapSkeletonDraw* draw);  // instanced
void sub_14031a070(MapObjectModel* model, Eva::EmDrawContext* context, int flags, void* arg4, void* arg5, int arg6);
void sub_14031a890(MapObjectModel* model, Eva::EmDrawContext* context, int flags, void* arg4, void* arg5, int arg6,
                   void* arg7);
void sub_140323430(void* resource);  // drops a reference
std::string sub_140321b70(const std::string& name);  // the name of a node without its suffix. GUESS
int sub_140323480(MapModelNode* node, const char* name);  // index of a bone, -1 for none
void sub_140323940(MapModelNode* node, void* object, const EmMatrix& matrix);  // moves its EmObject

static inline void SetPhysicsMatrix(Game::Common::CharaAttachPhysics* physics, const EmMatrix& matrix) {
    Game::Battle::SetAttachmentMatrix(reinterpret_cast<Game::Battle::FpfAttachment*>(physics), &matrix);
}

MapObjectModel::MapObjectModel() {
    m_object = nullptr;
    m_nodes.clear();
    m_materials.clear();
    m_node = nullptr;
    m_unknown038 = nullptr;
    m_motions[0] = nullptr;
    m_motions[1] = nullptr;
    m_eva_objects.clear();
    m_skeletons.clear();
    m_draw_object = nullptr;
    m_draw_skeleton = nullptr;
    m_physics_data = nullptr;
    m_physics = nullptr;
    m_channels[0].Init();
    m_channels[1].Init();
    m_unknown1b8 = 0;
    m_node_index = 0;
    m_unknown260 = Eva::EmMathConst::vW;
    m_unknown270 = 10.0f;
    m_unknown274 = 1.0f;
    m_unknown290 = Eva::EmMathConst::vZero;
    m_mirror_flags = 0;
    _mm_storeu_ps(&m_mirror_plane.x, _mm_setzero_ps());
}

MapObjectModel::~MapObjectModel() { Release(); }

static inline bool HasBone(const std::vector<MapObjectModel::NodeBone>& bones, int bone) {
    for (int i = 0; i < static_cast<int>(bones.size()); ++i) {
        if (bones[i].bone == bone) return true;
    }
    return false;
}

// Joins every node of `object` to the bone of the same name, for each node of
// the model. Flag 0x10 says that there is one, 0x20 that it has node flag 0x100000.
void MapObjectModel::BindNodes(MapObject* object, int node_num) {
    m_object = object;
    m_matrix = object->m_matrix;
    m_unknown1b8 &= ~0x30;
    m_node_bones.clear();
    m_draw_bones.clear();
    size_t num = m_nodes.size();
    if (num == 0) return;
    m_node_bones.reserve(num);
    for (unsigned int i = 0; i < m_nodes.size(); ++i) {
        std::vector<NodeBone> bones;
        m_node_bones.push_back(bones);
    }
    if (node_num > 0) {
        for (int i = 0; i < static_cast<int>(m_nodes.size()); ++i) {
            m_node_bones[i].reserve(node_num);
            m_node_bones[i].clear();
        }
        m_draw_bones.reserve(node_num);
        m_draw_bones.clear();
    }
    for (int i = 0; i < static_cast<int>(m_nodes.size()); ++i) {
        MapModelNode* model = m_nodes[i];
        for (int k = 0; MapNode* node = object->sub_140337380(k); ++k) {
            std::string name;
            name = sub_140321b70(node->m_name->c_str());
            int bone = sub_140323480(model, name.c_str());
            if (bone != -1) {
                std::vector<NodeBone>& bones = m_node_bones[i];
                if (!HasBone(bones, bone)) {
                    NodeBone entry;
                    entry.node = k;
                    entry.bone = bone;
                    entry.part = FindPart(i, bone);
                    bones.push_back(entry);
                    m_unknown1b8 |= 0x10;
                    if (object->sub_140337380(k)->m_flags & 0x100000) m_unknown1b8 |= 0x20;
                }
            }
        }
        sub_140323940(model, model->m_unknown18, m_matrix);
        if (MapModelNode* draw_node = m_node) {
            for (int k = 0; MapNode* node = object->sub_140337380(k); ++k) {
                std::string name;
                name = sub_140321b70(node->m_name->c_str());
                int bone = sub_140323480(draw_node, name.c_str());
                if (bone != -1 && !HasBone(m_draw_bones, bone)) {
                    NodeBone entry;
                    entry.node = k;
                    entry.bone = bone;
                    entry.part = FindPart(i, bone);
                    m_draw_bones.push_back(entry);
                    m_unknown1b8 |= 0x10;
                    if (object->sub_140337380(k)->m_flags & 0x100000) m_unknown1b8 |= 0x20;
                }
            }
            sub_140323940(draw_node, draw_node->m_unknown18, m_matrix);
        }
    }
}

void MapObjectModel::StartPhysics(int arg) {
    if (m_physics) m_physics->Start(arg);
}

// Adds the shown parts of the model to the shadow map.
int MapObjectModel::AddToShadow(MapShadow* shadow, float height) {
    m_unknown1b8 &= ~0x200;
    if (m_nodes.size() == 0) return 0;
    if (m_nodes[0]->m_unknown18) return shadow->addObject(m_eva_objects[0], 2.5f, height);
    return shadow->addObject(m_skeletons[0], m_matrix, 2.5f, height);
}


// Makes the bodies of the first skeleton, when the model has data for them.
void MapObjectModel::CreatePhysics(MapPhysicsWorld* physics) {
    if (m_physics) {
        delete m_physics;
        m_physics = nullptr;
    }
    if (physics && m_physics_data && m_skeletons.size() && m_skeletons[0]) {
        m_physics = MAP_NEW Game::Common::CharaAttachPhysics(
            reinterpret_cast<Game::Common::CharaWorld778*>(physics), m_skeletons[0], nullptr, 0, 0);
        m_physics->Setup(m_physics_data->m_container, 1.0f, 0);
        SetPhysicsMatrix(m_physics, m_matrix);
    }
}

void MapObjectModel::ReleasePhysics(int stop) {
    if (m_physics) {
        if (stop) m_physics->Stop(stop);
        delete m_physics;
        m_physics = nullptr;
    }
}

void MapObjectModel::DrawParts(Eva::EmDrawContext* context, int flags, void* arg3, void* arg4, int custom,
                               void* arg6) {
    if (m_nodes.size() == 0 || (m_unknown1b8 & 0x400)) return;
    context->SetFrustumCullingEnable(m_unknown1b8 & 0x800, nullptr, nullptr);
    if (m_nodes[0]->m_unknown18) {
        sub_14031a070(this, context, flags, arg3, arg4, custom);
    } else {
        sub_14031a890(this, context, flags, arg3, arg4, custom, arg6);
    }
}

void MapObjectModel::Draw(Eva::EmDrawContext* context, void* arg2) {
    if (m_draw_object) {
        DrawObject(context, 0);
    } else if (m_draw_skeleton) {
        DrawSkeleton(context, 0, arg2);
    } else {
        DrawParts(context, 0x171, nullptr, nullptr, 0, arg2);
    }
}

void MapObjectModel::DrawCustom(Eva::EmDrawContext* context, void* arg2) {
    if (m_draw_object) {
        DrawObject(context, 1);
    } else if (m_draw_skeleton) {
        DrawSkeleton(context, 1, arg2);
    } else {
        DrawParts(context, 0x171, nullptr, nullptr, 1, arg2);
    }
}

// Draws the whole object without materials. A mirror image chooses the side to cull.
void MapObjectModel::DrawObject(Eva::EmDrawContext* context, int textures) {
    Eva::EmObject* object = m_draw_object;
    switch (m_mirror_flags & 6) {
    case 2:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(1));
        break;
    case 4:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
        break;
    }
    context->SetMaterialEnable(0);
    context->SetTextureEnable(textures);
    object->Draw(context, static_cast<Eva::EmObjectConfig::DrawMode>(0));
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

void MapObjectModel::DrawSkeleton(Eva::EmDrawContext* context, int textures, void* instance) {
    Eva::Skeleton* skeleton = m_draw_skeleton;
    switch (m_mirror_flags & 6) {
    case 2:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(1));
        break;
    case 4:
        context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
        break;
    }
    context->SetMaterialEnable(0);
    context->SetTextureEnable(textures);
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(0));
    if (instance) {
        MapSkeletonDraw draw;
        draw.context = context;
        draw.instance = *static_cast<void**>(instance);
        draw.matrix = Eva::EmMathConst::mIdentity;
        sub_140317070(skeleton, &draw);
    } else {
        MapSkeletonDraw draw;
        draw.context = context;
        draw.matrix = m_matrix;
        sub_14027b100(skeleton, &draw);
    }
    context->GetGeDeviceContext()->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

// 0 for a model of EmObjects, 1 for one of skeletons, -1 for an empty one.
int MapObjectModel::GetNodeKind() const {
    if (m_nodes.size() == 0) return -1;
    return m_nodes[0]->m_unknown18 == nullptr;
}

int MapObjectModel::GetDrawKind() const {
    if (m_draw_object) return 0;
    if (m_draw_skeleton) return 1;
    if (m_nodes.size() == 0) return -1;
    return m_nodes[0]->m_unknown18 == nullptr;
}

int MapObjectModel::HasAnimation() const { return m_clips[0].GetNum() || m_clips[1].GetNum(); }

void MapObjectModel::ClearPass(int arg) {
    m_unknown1b8 &= ~0xf00;
    if (arg) m_unknown1b8 |= 0x800;
    for (MapModelPart& part : m_model_parts) part.m_flags &= ~0x40000;
}

void MapObjectModel::SetPartFlag10000() {
    for (MapModelPart& part : m_model_parts) part.m_flags |= 0x10000;
}

int MapObjectModel::IsUnknownB9a0() const { return m_unknown1b8 & 0x400; }

int MapObjectModel::IsUnknownB9b0() const { return m_unknown1b8 & 0x200; }

int MapObjectModel::IsUnknownB9c0() const { return m_unknown1b8 & 0x100; }

void MapObjectModel::StopPhysics(int arg) {
    if (m_physics) m_physics->Stop(arg);
}

// Starts both animations again.
void MapObjectModel::Restart(MapObject*) {
    if (m_motions[0]) m_channels[0].Restart();
    if (m_motions[1]) m_channels[1].Restart();
    if (Game::Common::CharaAttachPhysics* physics = m_physics) {
        physics->m_rate_changed = 1;
        physics->m_rate110 = 0.0f;
        physics->m_rate114 = 0.0f;
    }
}

// Moves the model. Flag 0x1000 says that the place has changed.
void MapObjectModel::SetMatrix(const EmMatrix& matrix) {
    if (!(m_matrix.m[0][0] == matrix.m[0][0] && m_matrix.m[0][1] == matrix.m[0][1] &&
          m_matrix.m[0][2] == matrix.m[0][2] && m_matrix.m[0][3] == matrix.m[0][3] &&
          m_matrix.m[1][0] == matrix.m[1][0] && m_matrix.m[1][1] == matrix.m[1][1] &&
          m_matrix.m[1][2] == matrix.m[1][2] && m_matrix.m[1][3] == matrix.m[1][3] &&
          m_matrix.m[2][0] == matrix.m[2][0] && m_matrix.m[2][1] == matrix.m[2][1] &&
          m_matrix.m[2][2] == matrix.m[2][2] && m_matrix.m[2][3] == matrix.m[2][3] &&
          m_matrix.m[3][0] == matrix.m[3][0] && m_matrix.m[3][1] == matrix.m[3][1] &&
          m_matrix.m[3][2] == matrix.m[3][2] && m_matrix.m[3][3] == matrix.m[3][3])) {
        m_unknown1b8 |= 0x1000;
    }
    m_matrix = matrix;
    sub_140096320(&m_inverse, &matrix);
    for (unsigned int i = 0; i < m_eva_objects.size(); ++i) m_eva_objects[i]->SetBaseMatrix(matrix);
    if (m_draw_object) m_draw_object->SetBaseMatrix(matrix);
    if (m_physics) SetPhysicsMatrix(m_physics, matrix);
}

// Puts parts into a group; a negative group takes them out.
void MapObjectModel::SetGroup(const MapModelGroup* parts, int group) {
    const auto end = parts->m_parts.end();
    int flags = 0x20000;
    if (group >= 0) flags = group + 1;
    std::for_each(parts->m_parts.begin(), end, [=](short i) {
        MapModelPart& part = m_model_parts[i];
        part.m_flags = (part.m_flags & 0xfffdfff0) | flags;
    });
}

// Gives back all resources and sets the animations to their start values.
void MapObjectModel::Release() {
    delete m_physics;
    for (unsigned int i = 0; i < m_eva_objects.size(); ++i) m_eva_objects[i]->Uninstantiate();
    for (unsigned int i = 0; i < m_skeletons.size(); ++i) delete m_skeletons[i];
    if (m_draw_object) m_draw_object->Uninstantiate();
    delete m_draw_skeleton;
    for (unsigned int i = 0; i < m_nodes.size(); ++i) sub_140323430(m_nodes[i]);
    if (m_node) sub_140323430(m_node);
    for (unsigned int i = 0; i < m_materials.size(); ++i) sub_140323430(m_materials[i]);
    if (m_unknown038) sub_140323430(m_unknown038);
    if (m_motions[0]) sub_140323430(m_motions[0]);
    if (m_motions[1]) sub_140323430(m_motions[1]);
    if (m_physics_data) sub_140323430(m_physics_data);
    m_nodes.clear();
    m_eva_objects.clear();
    m_skeletons.clear();
    m_draw_object = nullptr;
    m_draw_skeleton = nullptr;
    m_clips[0].Clear();
    m_clips[1].Clear();
    m_materials.clear();
    m_node = nullptr;
    m_unknown038 = nullptr;
    m_motions[0] = nullptr;
    m_motions[1] = nullptr;
    m_physics_data = nullptr;
    m_physics = nullptr;
    m_node_bones.clear();
    m_draw_bones.clear();
    m_unknown228.clear();
    m_model_parts.clear();
    m_node_ids.clear();
    m_unknown1b8 &= 0xf;
    m_channels[0].Reset();
    m_channels[1].Reset();
}

void MapObjectModel::ClearPartFlag10000() {
    for (MapModelPart& part : m_model_parts) part.m_flags &= ~0x10000;
}

}  // namespace XG
