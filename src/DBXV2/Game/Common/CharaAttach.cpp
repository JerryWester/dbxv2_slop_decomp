#include "Game/Common/CharaAttach.h"
#include <algorithm>
#include <cstring>
#include <functional>
#include <string>
#include "DynToon/DynToonLightSource.h"
#include "DynToon/DynToonMaterialBlockMapper.h"
#include "DynToon/DynToonRUController.h"
#include "Eva/Animation.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmShaderContext.h"
#include "Eva/Model.h"
#include "Eva/Skeleton.h"
#include "Eva/SkeletonMotioner.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/AttachResource.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAttachPhysics.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneDynToonLightManager.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Game {

namespace Battle {
struct FpfAttachment;
void SetAttachmentMatrix(FpfAttachment* attachment, const Eva::EmMatrix* matrix);  // 0x140354e00
}  // namespace Battle

namespace Common {

// What the model draw functions take. GUESS: names.
struct ModelDrawParam {
    ModelDrawParam(Eva::EmDrawContext* context_, const Eva::EmMatrix& world_, const Eva::EmMatrix& prev_world_,
                   const Eva::EmMatrix* prev_global_, const Eva::EmMatrix* prev_skin_,
                   const std::vector<CharaAttach::MaterialGroups>* groups_, int group_mask_)
        : context(context_), world(world_), prev_world(prev_world_), prev_global(prev_global_), prev_skin(prev_skin_),
          groups(groups_), group_mask(group_mask_) {}

    Eva::EmDrawContext* context;
    Eva::EmMatrix world;                                    // +0x10
    Eva::EmMatrix prev_world;                               // +0x50
    const Eva::EmMatrix* prev_global;                       // +0x90
    const Eva::EmMatrix* prev_skin;                         // +0x98
    const std::vector<CharaAttach::MaterialGroups>* groups;  // +0xa0
    int group_mask;                                         // +0xa8, 0: everything
};
struct ModelShadowParam {
    ModelShadowParam(Eva::EmDrawContext* context_, const Eva::EmMatrix& world_) : context(context_), world(world_) {}

    Eva::EmDrawContext* context;
    Eva::EmMatrix world;  // +0x10
};
void DrawModel(Eva::Skeleton* skeleton, const ModelDrawParam& param);          // 0x14027a830
void DrawModelShadow(Eva::Skeleton* skeleton, const ModelShadowParam& param);  // 0x14027b100
void ApplyAnimator(Eva::Skeleton* skeleton, Eva::SkeletonAnimator* animator);  // 0x14027aee0
void InvertMatrix(Eva::EmMatrix* out, const Eva::EmMatrix* matrix);            // 0x140096320

namespace {

// GUESS: meanings, from the names of the constants the functors set.
const Eva::EmShaderDriverPsId PS_ID_GLARE = static_cast<Eva::EmShaderDriverPsId>(0x1a);
const Eva::EmShaderParamId PARAM_COLOR = static_cast<Eva::EmShaderParamId>(0x74);
const Eva::EmShaderParamId PARAM_POSITION = static_cast<Eva::EmShaderParamId>(0x76);

// Puts back the colour of the "ballon_" material after it is drawn.
class DBLMaterialCallbackEnd : public Eva::IEmMaterialCallbackFunctor {
public:
    explicit DBLMaterialCallbackEnd(const Eva::EmVector& color) : m_color(color) {}

    void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) override {
        Eva::EmShaderDriverFlagSet flags;
        material->GetDriverFlag(flags);
        if (!flags.GetEnablePsId(PS_ID_GLARE)) material->SetParameter(PARAM_COLOR, &m_color.x, 4);
    }

protected:
    Eva::EmVector m_color;  // +0x10
};

// Scales that colour by the ball's node while the material is drawn.
class DBLMaterialCallbackBegin : public DBLMaterialCallbackEnd {
public:
    DBLMaterialCallbackBegin(const Eva::EmVector& color, const Eva::EmVector& position,
                             const std::function<void(Eva::EmVector&)>& get_scale)
        : DBLMaterialCallbackEnd(color), m_position(position), m_get_scale(get_scale) {}

    void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) override {
        Eva::EmShaderDriverFlagSet flags;
        material->GetDriverFlag(flags);
        if (!flags.GetEnablePsId(PS_ID_GLARE)) {
            material->SetParameter(PARAM_POSITION, &m_position.x, 4);
            Eva::EmVector scale;
            std::memset(&scale, 0, sizeof(scale));
            if (m_get_scale) m_get_scale(scale);
            Eva::EmVector color = m_color * scale;
            material->SetParameter(PARAM_COLOR, &color.x, 4);
            static const float one = 1.0f;
            material->SetParameter(static_cast<Eva::EmShaderParamId>(0x45), &one, 1);
        }
    }

private:
    Eva::EmVector m_position;                         // +0x20
    std::function<void(Eva::EmVector&)> m_get_scale;  // +0x30
};

// Whether the node is one of the model's own (it must not follow the parent).
inline bool IsOwnNode(const char* node_name) {
    const char* names[] = {GetCharaNodeSlotName(0), "x_x_"};
    std::string name(node_name);
    for (unsigned int i = 0; i < 2; ++i) {
        if (name.find(names[i]) != std::string::npos) return true;
    }
    return false;
}

inline unsigned int PackChannel(float value) {
    unsigned int v = static_cast<unsigned int>(value * 255.0f > 0.0f ? value * 255.0f : 0.0f);
    return v < 255 ? v : 255;
}

inline unsigned int PackColor(float r_, float g_, float b_, float a_) {
    unsigned int r = PackChannel(r_);
    unsigned int g = PackChannel(g_);
    unsigned int b = PackChannel(b_);
    unsigned int a = PackChannel(a_);
    return (((a << 8) | (r & 0xff)) << 16) | (((g << 8) | b) & 0xffffff);
}

}  // namespace

CharaAttach::CharaAttach()
    : m_resource(nullptr), m_skeleton(nullptr), m_sequencer(nullptr), m_materials(nullptr), m_parent(nullptr), m_node(-1),
      m_light(-1), m_world(Eva::EmMathConst::mIdentity), m_prev_world(Eva::EmMathConst::mIdentity), m_reset_velocity(1),
      m_prev_global(nullptr), m_prev_skin(nullptr), m_frame(0.0f), m_end_frame(-1.0f), m_loop_length(0.0f),
      m_physics(nullptr), m_physics_world(nullptr), m_physics_started(0), m_wind(Eva::EmMathConst::vW), m_wind_rate(0.0f),
      m_wind_attenuation(0.0f), m_flags(0), m_toon(0), m_has_afro(0), m_has_sub_buffer(0), m_sub_buffer_type(0),
      m_physics_rate(0.0f), m_has_dragon_ball(0) {}

inline CharaAttach::~CharaAttach() {
    UnregisterCallbacks();
    ReleasePhysics();
    if (m_prev_skin != nullptr) {
        delete[] m_prev_skin;
        m_prev_skin = nullptr;
    }
    if (m_prev_global != nullptr) {
        delete[] m_prev_global;
        m_prev_global = nullptr;
    }
}

void CharaAttach::Release() {
    UnregisterCallbacks();
    ReleasePhysics();
    m_node_links.clear();
    if (m_prev_skin != nullptr) {
        delete[] m_prev_skin;
        m_prev_skin = nullptr;
    }
    if (m_prev_global != nullptr) {
        delete[] m_prev_global;
        m_prev_global = nullptr;
    }
    m_skeleton = nullptr;
    m_sequencer = nullptr;
    m_materials = nullptr;
    m_resource = nullptr;
}

void CharaAttach::Create(AttachResource* resource, CharaWorld778* world) {
    if (resource == nullptr) return;
    Release();
    m_skeleton = resource->GetSkeleton();
    m_sequencer = resource->GetSequencer();
    m_resource = resource;
    if (m_skeleton != nullptr) {
        if (m_parent != nullptr) {
            m_node = m_parent->FindNodeIndex(resource->GetNodeName());
            for (unsigned int i = 0; i < m_skeleton->GetNodeNum(); ++i) {
                std::string name = m_skeleton->GetNodeName(i);
                if (name.find("SCD_DBall_") != std::string::npos) m_has_dragon_ball = 1;
                if (IsOwnNode(m_skeleton->GetNodeName(i))) continue;
                int parent_node = m_parent->FindNodeIndex(m_skeleton->GetNodeName(i));
                if (parent_node >= 0) {
                    NodeLink link = {static_cast<int>(i), parent_node};
                    m_node_links.push_back(link);
                }
            }
        }
        Eva::Skeleton* skeleton = m_skeleton;
        m_prev_global = XG_NEW Eva::EmMatrix[skeleton->GetNodeNum()];
        m_prev_skin = XG_NEW Eva::EmMatrix[skeleton->GetNodeNum()];
        if (m_skeleton != nullptr) {
            Eva::Model* model = m_skeleton->GetModel(0);
            if (model != nullptr) {
                m_materials = model->GetMaterial();
                if (m_materials != nullptr) {
                    m_callbacks.reserve(m_materials->GetSize());
                    for (int i = 0; i < m_materials->GetSize(); ++i) {
                        Eva::EmMaterial* material = m_materials->GetMaterial(i);
                        if (material != nullptr && m_has_dragon_ball) RegisterBallCallbacks(material, i);
                    }
                    m_callbacks.shrink_to_fit();
                }
                m_flags &= ~FLAG_UPDATED;
            }
        }
    }
}

void CharaAttach::SetParent(const Eva::Skeleton* parent) {
    if (m_resource != nullptr) m_node = parent->FindNodeIndex(m_resource->GetNodeName());
    m_parent = parent;
}

void CharaAttach::SetNode(int node) {
    m_node = node;
}

void CharaAttach::SetLight(int light) {
    m_light = light;
}

// Plays an animation of the resource from the given frame.
void CharaAttach::Play(const Animation& animation) {
    if (m_sequencer == nullptr) return;
    m_sequencer->SetId(animation.id);
    m_sequencer->SetFrame(animation.frame);
    m_sequencer->IsLooped(animation.loop);
    m_frame = animation.frame;
    m_end_frame = animation.end;
    if (m_end_frame <= 0.0f) m_end_frame = m_sequencer->GetFrameNum();
    m_loop_length = animation.loop_length;
    m_flags |= FLAG_ANIMATION;
}

void CharaAttach::StopAnimation() {
    if (m_sequencer != nullptr) m_flags &= ~FLAG_ANIMATION;
}

void CharaAttach::Animate(float dt) {
    if (m_sequencer == nullptr) return;
    if (m_flags & FLAG_ANIMATION) {
        m_frame += dt * 60.0f;
        if (m_frame >= m_end_frame) {
            if (m_sequencer->IsLooped()) {
                m_frame -= m_end_frame - m_loop_length;
            } else {
                m_flags &= ~FLAG_ANIMATION;
            }
        }
    } else {
        m_frame = m_end_frame;
    }
    m_sequencer->SetFrame(m_frame);
    m_sequencer->Calculate();
    Eva::SkeletonAnimator animator(m_sequencer);
    ApplyAnimator(m_skeleton, &animator);
}

// Moves the model to its node, copies the pose of the nodes it shares with the
// parent and steps the physics model.
void CharaAttach::Update(float dt, const Eva::EmMatrix& world, int arg) {
    if (m_skeleton == nullptr) return;
    float frames = dt * 60.0f;
    Eva::EmMatrix prev_world = m_world;
    m_world = world;
    if (m_parent != nullptr && m_node >= 0) {
        Eva::EmMatrix node = m_parent->GetNodeGlobalMatrix(m_node);
        m_world = *Battle::PostMultiplyMatrix(&node, &world);
    }
    if (!(m_flags & FLAG_KEEP_POSE)) {
        if (m_parent != nullptr) {
            for (NodeLink link : m_node_links) {
                if (link.parent_node != m_node) {
                    Eva::Transform& local = m_skeleton->GetNodeLocalTransform(link.node);
                    local = m_parent->GetNodeLocalTransform(link.parent_node);
                }
            }
        }
        m_skeleton->CalcNodeGlobalTransforms();
        m_skeleton->SolveNodeGlobalTransforms();
        m_skeleton->CalcNodeGlobalMatrices();
        UpdateLinkedNodes();
        if (m_physics != nullptr) {
            if (dt > 0.0f && (m_flags & FLAG_PHYSICS)) {
                if (m_wind_rate > 0.0f) {
                    Eva::EmVector wind = m_wind;
                    wind.v = _mm_mul_ps(wind.v, _mm_set1_ps(m_wind_rate));
                    for (int i = 0; i < m_physics->GetBodyNum(); ++i) {
                        CharaPartBody* body = m_physics->GetBody(i);
                        if (body != nullptr) {
                            CharaBodyId id = body->m_id;
                            Eva::EmVector velocity;
                            velocity.x = wind.x;
                            velocity.y = wind.y;
                            velocity.z = wind.z;
                            velocity.w = 1.0f;
                            float own[3];
                            body->GetVelocity(own);
                            velocity.v = _mm_add_ps(velocity.v, _mm_setr_ps(own[0], own[1], own[2], 0.0f));
                            if (id.IsValid() && m_physics_world != nullptr) static_cast<CharaAttachWorld*>(m_physics_world)->Func89A0(id, &velocity);
                        }
                    }
                    m_wind_rate -= frames * m_wind_attenuation;
                }
                if (m_flags & FLAG_PHYSICS_RATE) {
                    m_physics->SetBlend(m_physics_rate);
                    m_flags &= ~FLAG_PHYSICS_RATE;
                    m_physics_rate = 0.0f;
                }
                Battle::SetAttachmentMatrix(reinterpret_cast<Battle::FpfAttachment*>(m_physics), &m_world);
                m_physics->Update(1.0f / dt, 1);
                if (!(m_flags & FLAG_ANIMATION)) {
                    Battle::SetAttachmentMatrix(reinterpret_cast<Battle::FpfAttachment*>(m_physics), &prev_world);
                    m_physics->UpdateNodes(1);
                    Battle::SetAttachmentMatrix(reinterpret_cast<Battle::FpfAttachment*>(m_physics), &m_world);
                }
                if ((m_flags & FLAG_ANIMATION) && arg != 0) m_physics->MoveToNodes(1);
            }
        }
        m_skeleton->CalcNodeSkinMatrices(0);
    }
    m_flags |= FLAG_UPDATED;
}

// Gives the shared nodes the matrices of the parent, relative to the node the
// model hangs on.
void CharaAttach::UpdateLinkedNodes() {
    if (m_parent == nullptr) return;
    Eva::EmMatrix inverse;
    InvertMatrix(&inverse, &m_parent->GetNodeGlobalMatrix(m_node));
    const __m128 rows[4] = {inverse.r[0], inverse.r[1], inverse.r[2], inverse.r[3]};
    for (NodeLink link : m_node_links) {
        Eva::EmMatrix& out = m_skeleton->GetNodeGlobalMatrix(link.node);
        const Eva::EmMatrix in = m_parent->GetNodeGlobalMatrix(link.parent_node);
        Eva::EmMatrix res;
        res.r[0] = _mm_add_ps(
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[0][3]), rows[3]), _mm_mul_ps(_mm_set1_ps(in.m[0][2]), rows[2])),
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[0][0]), rows[0]), _mm_mul_ps(_mm_set1_ps(in.m[0][1]), rows[1])));
        res.r[1] = _mm_add_ps(
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[1][3]), rows[3]), _mm_mul_ps(_mm_set1_ps(in.m[1][2]), rows[2])),
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[1][0]), rows[0]), _mm_mul_ps(_mm_set1_ps(in.m[1][1]), rows[1])));
        res.r[2] = _mm_add_ps(
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[2][3]), rows[3]), _mm_mul_ps(_mm_set1_ps(in.m[2][2]), rows[2])),
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[2][0]), rows[0]), _mm_mul_ps(_mm_set1_ps(in.m[2][1]), rows[1])));
        res.r[3] = _mm_add_ps(
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[3][3]), rows[3]), _mm_mul_ps(_mm_set1_ps(in.m[3][2]), rows[2])),
            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(in.m[3][0]), rows[0]), _mm_mul_ps(_mm_set1_ps(in.m[3][1]), rows[1])));
        out = res;
    }
}

void CharaAttach::CreatePhysics(CharaWorld778* world) {
    if (m_physics != nullptr || m_resource == nullptr || m_skeleton == nullptr) return;
    if (m_resource->GetUnknownDFA0() > 1) return;
    m_physics = XG_NEW CharaAttachPhysics(world, m_skeleton, 0, 0, 0);
    if (m_physics == nullptr) return;
    m_physics_world = world;
    m_skeleton->CalcNodeGlobalTransforms();
    m_skeleton->SolveNodeGlobalTransforms();
    m_skeleton->CalcNodeGlobalMatrices();
    m_skeleton->CalcNodeSkinMatrices(0);
    const void* data = m_resource->GetPhysicsData();
    if (data == nullptr) return;
    Battle::SetAttachmentMatrix(reinterpret_cast<Battle::FpfAttachment*>(m_physics), &m_world);
    Eva::Transform node = m_parent->GetNodeGlobalTransform(m_parent->FindNodeIndex(m_resource->GetNodeName()));
    m_physics->Setup(data, (node.scale.x + node.scale.y + node.scale.z) * (1.0f / 3.0f), 1);
    if (world != nullptr) {
        m_physics->Start(1);
        m_physics_started = 1;
    }
    m_bodies.clear();
    for (int i = 0; i < m_physics->GetBodyNum(); ++i) {
        CharaPartBody* body = m_physics->GetBody(i);
        if (body != nullptr) {
            CharaBodyId id = body->m_id;
            if (id.IsValid()) {
                BodyLink link;
                link.body = i;
                link.value = static_cast<CharaAttachWorld*>(world)->GetBodyValue(id);
                m_bodies.push_back(link);
            }
        }
    }
    m_flags |= FLAG_PHYSICS | FLAG_PHYSICS_RATE;
}

CharaPartModel* CharaAttach::GetPhysics() {
    return m_physics;
}

// Stops the physics model and has the world delete it at its next step.
void CharaAttach::ReleasePhysics() {
    if (m_physics_started) {
        if (m_physics != nullptr) m_physics->Stop(1);
        m_physics_started = 0;
    }
    if (m_physics != nullptr) {
        m_physics->ClearActions(1);
        m_physics->ClearConstraints(1);
        m_physics->ClearBodies(1);
        CharaAttachPhysics* physics = m_physics;
        CharaWorld778* world = m_physics_world;
        typedef HavokCommandCallbackFunctor<CharaAttach> Functor;
        CharaAttachCommand command(
            world, 0, XG_NEW Functor(this, reinterpret_cast<Functor::Callback>(&CharaAttach::OnReleasePhysics)),
            reinterpret_cast<const CharaDataAttach*>(physics));
        CharaTaggedCommand* slot = static_cast<CharaTaggedCommand*>(world->AllocCommand(9));
        if (slot != nullptr) {
            slot->tag = 0x80000008;
            slot->body = command;
        }
    }
    m_physics = nullptr;
    m_physics_world = nullptr;
    m_bodies.clear();
}

void CharaAttach::OnReleasePhysics(void* world, int index, CharaPartModel* physics) {
    delete static_cast<CharaAttachPhysics*>(physics);
}

void CharaAttach::SetPhysicsEnable(int enable) {
    m_flags = enable ? m_flags | FLAG_PHYSICS : m_flags & ~FLAG_PHYSICS;
}

void CharaAttach::SetPhysicsRate(float rate) {
    m_flags |= FLAG_PHYSICS_RATE;
    m_physics_rate = rate;
}

void CharaAttach::SetBodyValues(unsigned int value) {
    if (value >= 32) return;
    if (m_physics != nullptr) {
        for (int i = 0; i < m_physics->GetBodyNum(); ++i) {
            CharaPartBody* body = m_physics->GetBody(i);
            if (body != nullptr) {
                CharaBodyId id = body->m_id;
                if (id.IsValid() && m_physics_world != nullptr) m_physics_world->Func8870(id, value);
            }
        }
    }
}

void CharaAttach::RestoreBodyValues() {
    if (m_physics == nullptr) return;
    for (const BodyLink& link : m_bodies) {
        CharaPartBody* body = m_physics->GetBody(link.body);
        if (body != nullptr) {
            CharaBodyId id = body->m_id;
            if (id.IsValid() && m_physics_world != nullptr) m_physics_world->Func8870(id, link.value);
        }
    }
}

// A push that fades by the attenuation each frame.
void CharaAttach::SetWind(const Eva::EmVector& wind, float attenuation) {
    m_wind = wind;
    m_wind_attenuation = attenuation;
    m_wind_rate = 1.0f;
}

void CharaAttach::SetMainCluster(int cluster) {
    if (m_resource != nullptr) {
        m_resource->GetController()->SetMainCluster(cluster);
        UpdateClusterParameter();
    }
}

void CharaAttach::SetBlendCluster(int cluster) {
    if (m_resource != nullptr) {
        m_resource->GetController()->SetBlendCluster(cluster);
        UpdateClusterParameter();
    }
}

void CharaAttach::SetMainClusterOr(int cluster, int fallback) {
    if (m_resource != nullptr) {
        DynToon::DynToonRUController* controller = m_resource->GetController();
        if (controller->IsExsistCluster(cluster)) {
            controller->SetMainCluster(cluster);
            UpdateClusterParameter();
        } else if (controller->IsExsistCluster(fallback)) {
            controller->SetMainCluster(fallback);
            UpdateClusterParameter();
        }
    }
}

void CharaAttach::SetBlendRatio(float ratio) {
    if (m_resource != nullptr) {
        m_resource->GetController()->SetBlendRatio(ratio);
        UpdateClusterParameter();
    }
}

void CharaAttach::ResetClusters() {
    if (m_resource != nullptr) {
        DynToon::DynToonRUController* controller = m_resource->GetController();
        controller->SetMainCluster(m_resource->GetDefaultCluster());
        controller->SetBlendCluster(m_resource->GetDefaultCluster());
        controller->SetBlendRatio(0.0f);
        UpdateClusterParameter();
    }
}

// Tells the materials with a cluster technique how much of cluster 1 is off.
void CharaAttach::UpdateClusterParameter() {
    DynToon::DynToonRUController* controller = m_resource->GetController();
    if (controller == nullptr || m_materials == nullptr) return;
    for (int i = 0; i < m_materials->GetSize(); ++i) {
        Eva::EmMaterial* material = m_materials->GetMaterial(i);
        int technique = material->GetTechIndex();
        if (m_cluster_techniques.end() != std::find(m_cluster_techniques.begin(), m_cluster_techniques.end(), technique)) {
            int main_cluster = controller->GetMainCluster();
            int blend_cluster = controller->GetBlendCluster();
            float value = 0.0f;
            if (main_cluster == 1) {
                value = 0.0f;
            } else if (blend_cluster != 1) {
                value = 1.0f;
            } else {
                value = 1.0f - controller->GetBlendRatio();
            }
            material->SetParameter(static_cast<Eva::EmShaderParamId>(0x40), &value, 1);
        }
    }
}

// Overrides the four colours of the toon blocks whose material has the name.
void CharaAttach::SetCustomColors(const char* material, const float (*colors)[4], int enable) {
    DynToon::TRUColorCustomizer* customizer = m_resource->GetController()->GetColorCustomizer();
    if (customizer == nullptr) return;
    Eva::EmMaterialContainer* materials = m_skeleton->GetModel(0)->GetMaterial();
    if (materials == nullptr) return;
    DynToon::DynToonMaterialBlockMapper mapper;
    mapper.Build(materials);
    for (int i = 0; i < materials->GetSize(); ++i) {
        std::string name = materials->GetMaterial(i)->GetMaterialName();
        if (name.find(material) == std::string::npos) continue;
        unsigned int block = mapper.GetBlockIndex(i);
        DynToon::TRUColorCustomizer::BlockCustomColors block_colors;
        customizer->GetColorCustomizeColors(block_colors, block);
        block_colors.colors[0] = PackColor(colors[0][0], colors[0][1], colors[0][2], colors[0][3]);
        block_colors.colors[1] = PackColor(colors[1][0], colors[1][1], colors[1][2], colors[1][3]);
        block_colors.colors[2] = PackColor(colors[2][0], colors[2][1], colors[2][2], colors[2][3]);
        block_colors.colors[3] = PackColor(colors[3][0], colors[3][1], colors[3][2], colors[3][3]);
        block_colors.enable = enable;
        customizer->SetColorCustomizeEnable(1);
        customizer->SetColorCustomizeColors(block, block_colors);
    }
}

void CharaAttach::SetMaterialParameter(int material, Eva::EmShaderParamId id, float value) {
    if (m_materials != nullptr) {
        Eva::EmMaterial* target = m_materials->GetMaterial(material);
        if (target != nullptr) target->SetParameter(id, &value, 1);
    }
}

void CharaAttach::BeginToon() {
    m_toon = 1;
    // GUESS: the techniques with a cluster ratio.
    const RenderPass::RenderTechniqueId techniques[] = {
        static_cast<RenderPass::RenderTechniqueId>(0xb8),
        static_cast<RenderPass::RenderTechniqueId>(0xb9),
        static_cast<RenderPass::RenderTechniqueId>(0xba),
    };
    for (unsigned int i = 0; i < 3; ++i) {
        int index = RenderPass::GetTechIndex(techniques[i]);
        m_cluster_techniques.push_back(index);
    }
}

void CharaAttach::EndToon() {
    m_toon = 0;
    std::vector<int> empty;
    m_cluster_techniques.swap(empty);
}

// Draws the model through one of the scene's character sub buffers.
void CharaAttach::SetSubBuffer(int type, const int* index) {
    if (!m_toon) return;
    if (AttachResource* resource = m_resource) {
        ToonFlags flags = *resource->GetToonFlags();
        ApplySubBufferFlags(&flags, type);
        resource->SetToonFlags(flags);
        SubBufferFunctor* functor = static_cast<SubBufferFunctor*>(resource->GetFunctor(1));
        if (functor != nullptr) {
            functor->m_index = *index;
            ApplySubBufferDrawType(type, index);
        }
    }
    m_sub_buffer_type = type;
    BuildMaterialGroups();
}

// GUESS: name. Gives the sub buffer its defaults back. A function of its own:
// only then does the compiler expand the constructor of the parameters.
static inline void ResetSubBufferDraw(const int* index) {
    Scene* scene = Scene::GetInstancePtr();
    if (scene == nullptr) return;
    int buffer = *index;
    if (buffer < 0) return;
    CharaSubBufferDrawParam param;
    scene->SetCharaSubBufferDraw(buffer, param);
}

void CharaAttach::ResetSubBuffer() {
    if (!m_toon) return;
    if (AttachResource* resource = m_resource) {
        resource->ResetToonFlags();
        SubBufferFunctor* functor = static_cast<SubBufferFunctor*>(resource->GetFunctor(1));
        if (functor != nullptr) {
            ResetSubBufferDraw(&functor->m_index);
            functor->m_index = -1;
        }
    }
    m_sub_buffer_type = 0;
    BuildMaterialGroups();
}

void CharaAttach::SetSubBufferValue(int value) {
    if (m_toon && m_resource != nullptr) {
        SubBufferFunctor* functor = static_cast<SubBufferFunctor*>(m_resource->GetFunctor(1));
        if (functor != nullptr) functor->m_value = value;
    }
}

void CharaAttach::RefreshMaterialGroups() {
    if (m_toon) BuildMaterialGroups();
}

void CharaAttach::ApplySubBufferFlags(ToonFlags* flags, int type) {
    switch (type) {
    case 1:
    case 4:
        flags->Set(3);
        flags->Set(5);
        flags->Set(6);
        break;
    case 2:
        flags->Set(0);
        flags->Set(1);
        flags->Set(4);
        flags->Set(5);
        flags->Set(6);
        break;
    case 3:
        flags->Set(0);
        flags->Set(1);
        flags->Set(4);
        flags->Set(5);
        flags->Set(6);
        flags->Set(7);
        break;
    case 5:
        flags->Set(8);
        flags->Set(9);
        flags->Set(10);
        flags->Set(11);
        flags->Set(12);
        break;
    case 6:
        flags->bits.reset();
        flags->Set(13);
        break;
    }
    flags->m_unk08 = 1;
}

void CharaAttach::ApplySubBufferDrawType(int type, const int* index) {
    Scene* scene = Scene::GetInstancePtr();
    if (scene == nullptr) return;
    int buffer = *index;
    if (buffer < 0) return;
    CharaSubBufferDrawParam param;
    scene->GetCharaSubBufferDraw(buffer, param);
    switch (type) {
    case 0:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(0));
        break;
    case 1:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(1));
        break;
    case 2:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(2));
        break;
    case 3:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(3));
        break;
    case 4:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(4));
        break;
    case 5:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(5));
        break;
    case 6:
        scene->SetCharaSubBufferDrawType(buffer, static_cast<Scene::CharaSubBufferDrawType>(6));
        break;
    }
}

// Sorts the materials into the groups the passes draw.
void CharaAttach::BuildMaterialGroups() {
    m_material_groups.clear();
    m_has_afro = 0;
    m_has_sub_buffer = 0;
    if (!m_toon) return;
    const Eva::EmMaterialContainer* materials = m_materials;
    if (materials == nullptr) return;
    MaterialGroups groups;
    const char* afro_names[] = {"afro"};
    ToonFlags flags = *m_resource->GetToonFlags();
    if (m_sub_buffer_type != 0) ApplySubBufferFlags(&flags, m_sub_buffer_type);
    for (int i = 0; i < materials->GetSize(); ++i) {
        const Eva::EmMaterial* material = materials->GetMaterial(i);
        if (material == nullptr) continue;
        std::string name = material->GetMaterialName();
        int group = GROUP_DEPTH | GROUP_COLOR;
        unsigned int resource_flags = m_resource != nullptr ? m_resource->GetFlags() : 0;
        if (resource_flags & 0x100) {
            for (unsigned int j = 0; j < 1; ++j) {
                if (name == afro_names[j]) {
                    group = (group & ~GROUP_DEPTH) | GROUP_DEPTH_AFRO;
                    m_has_afro = 1;
                }
            }
        }
        if (flags.bits.test(3)) {
            group = (group & ~GROUP_COLOR) | GROUP_SUB_COLOR;
            if (group & GROUP_DEPTH_AFRO) {
                group = (group & ~GROUP_DEPTH_AFRO) | GROUP_SUB_DEPTH_AFRO;
            } else {
                group = (group & ~GROUP_DEPTH) | GROUP_SUB_DEPTH;
            }
            m_has_sub_buffer = 1;
        }
        groups.insert(MaterialGroups::value_type(i, group));
    }
    m_material_groups.push_back(groups);
}

// Points the light functor of the resource at the light of this model.
void CharaAttach::UpdateToonLight(Eva::EmDrawContext* context, const Eva::EmMatrix* world) {
    ToonLightFunctor* functor = static_cast<ToonLightFunctor*>(m_resource->GetFunctor(0));
    if (functor == nullptr) return;
    SceneDynToonLightManager* manager = SceneDynToonLightManager::GetInstancePtr();
    if (manager == nullptr) return;
    const DynToon::IDynToonLightSource* light = manager->GetLightSource(m_light);
    if (light == nullptr) light = manager->GetUnlitLightSource();
    functor->m_light = light;
    Eva::EmMatrix inverse;
    InvertMatrix(&inverse, world);
    if (light != nullptr) {
        light->GetPosition(functor->m_position);
    } else {
        functor->m_position.Set(0.0f, 0.0f, 0.0f, 1.0f);
    }
    __m128 xy = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(functor->m_position.y), inverse.r[1]),
                           _mm_mul_ps(_mm_set1_ps(functor->m_position.x), inverse.r[0]));
    functor->m_position.v =
        _mm_add_ps(_mm_add_ps(xy, _mm_mul_ps(_mm_set1_ps(functor->m_position.z), inverse.r[2])), inverse.r[3]);
}

void CharaAttach::DrawColor(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr && !m_has_sub_buffer) {
        context->GetGeDeviceContext();
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
        UpdateToonLight(context, &m_world);
        DrawModel(m_skeleton, ModelDrawParam(context, m_world, m_world, nullptr, nullptr, &m_material_groups, GROUP_COLOR));
    }
}

void CharaAttach::DrawDepthAfro(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr && m_has_afro && !m_has_sub_buffer) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        context->GetGeDeviceContext();
        context->SetMaterialEnable(0);
        context->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        DrawModel(m_skeleton,
                  ModelDrawParam(context, m_world, m_world, nullptr, nullptr, &m_material_groups, GROUP_DEPTH_AFRO));
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
    }
}

void CharaAttach::DrawDepth(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr && !m_has_sub_buffer) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        context->GetGeDeviceContext();
        context->SetMaterialEnable(0);
        context->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        DrawModel(m_skeleton, ModelDrawParam(context, m_world, m_world, nullptr, nullptr, &m_material_groups, GROUP_DEPTH));
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
    }
}

void CharaAttach::DrawShadow(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        context->SetMaterialEnable(0);
        context->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        DrawModelShadow(m_skeleton, ModelShadowParam(context, m_world));
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
        device->SetClipPlaneFlag(0);
        context->SetPrevPaletteMatrixEnable(0);
    }
}

void CharaAttach::DrawSubColor(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr && m_has_sub_buffer) {
        context->GetGeDeviceContext();
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
        UpdateToonLight(context, &m_world);
        DrawModel(m_skeleton,
                  ModelDrawParam(context, m_world, m_world, nullptr, nullptr, &m_material_groups, GROUP_SUB_COLOR));
    }
}

void CharaAttach::DrawSubDepthAfro(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr && m_has_sub_buffer && m_has_afro) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        context->GetGeDeviceContext();
        context->SetMaterialEnable(0);
        context->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        DrawModel(m_skeleton,
                  ModelDrawParam(context, m_world, m_world, nullptr, nullptr, &m_material_groups, GROUP_SUB_DEPTH_AFRO));
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
    }
}

void CharaAttach::DrawSubDepth(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr && m_has_sub_buffer) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        context->GetGeDeviceContext();
        context->SetMaterialEnable(0);
        context->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        DrawModel(m_skeleton,
                  ModelDrawParam(context, m_world, m_world, nullptr, nullptr, &m_material_groups, GROUP_SUB_DEPTH));
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
    }
}

// Draws with the matrices of the last call as the previous ones and keeps the
// current ones for the next call.
void CharaAttach::DrawVelocity(Eva::EmDrawContext* context) {
    if ((m_flags & FLAG_UPDATED) && m_skeleton != nullptr) {
        Eva::EmShaderContext* shader = context->GetShaderContext();
        context->GetGeDeviceContext();
        context->SetMaterialEnable(0);
        context->SetTextureEnable(0);
        shader->SetSkinningEnable(1, 0);
        const Eva::EmMatrix* prev_world = &m_prev_world;
        const Eva::EmMatrix* prev_global = m_prev_global;
        const Eva::EmMatrix* prev_skin = m_prev_skin;
        if (m_reset_velocity) {
            prev_world = &m_world;
            prev_global = m_skeleton->GetNodeGlobalMatrices();
            prev_skin = m_skeleton->GetNodeSkinMatrices();
            m_reset_velocity = 0;
        }
        DrawModel(m_skeleton, ModelDrawParam(context, m_world, *prev_world, prev_global, prev_skin, nullptr, 0));
        if (context->GetPrevPaletteMatrixEnable()) {
            m_prev_world = m_world;
            std::memcpy(m_prev_global, m_skeleton->GetNodeGlobalMatrices(), sizeof(Eva::EmMatrix) * m_skeleton->GetNodeNum());
            std::memcpy(m_prev_skin, m_skeleton->GetNodeSkinMatrices(), sizeof(Eva::EmMatrix) * m_skeleton->GetNodeNum());
        }
        context->SetMaterialEnable(1);
        context->SetTextureEnable(1);
    }
}

void CharaAttach::ResetVelocity() {
    m_reset_velocity = 1;
}

// The "ballon_" materials of a worn dragon ball take their glow from the node
// SCD_DBall_n of the model, n being the last but one letter of the name.
void CharaAttach::RegisterBallCallbacks(Eva::EmMaterial* material, int index) {
    if (std::strcmp(material->GetTechName(), "TOON_DBL_ACS") != 0) return;
    std::string name = material->GetMaterialName();
    if (name.find("ballon_") != std::string::npos) {
        std::string node_name = "SCD_DBall_" + name.substr(name.size() - 2, 1);
        int node = m_skeleton->FindNodeIndex(node_name.c_str());
        if (node != -1) {
            const Eva::Transform& transform = m_skeleton->GetNodeLocalTransform(node);
            Eva::EmVector color;
            color.Set(0.0f, 0.0f, 0.0f, 0.0f);
            material->GetParameter(PARAM_COLOR, &color.x, 4);
            DBLMaterialCallbackBegin* begin =
                XG_NEW DBLMaterialCallbackBegin(color, transform.translate, [this](Eva::EmVector& scale) {
                    scale = m_parent->GetNodeGlobalTransform(m_node).scale;
                    if (m_sub_buffer_type == 2) {
                        scale.w = 1.0f;
                        scale.z = 1.0f;
                    }
                });
            if (material->RegisterCallback(static_cast<Eva::EmMaterialCallbackId>(1), begin)) {
                MaterialCallback callback = {index, 1, begin};
                m_callbacks.push_back(callback);
            } else {
                delete begin;
            }
            DBLMaterialCallbackEnd* end = XG_NEW DBLMaterialCallbackEnd(color);
            if (material->RegisterCallback(static_cast<Eva::EmMaterialCallbackId>(3), end)) {
                MaterialCallback callback = {index, 3, end};
                m_callbacks.push_back(callback);
            } else {
                delete end;
            }
        }
    }
}

void CharaAttach::UnregisterCallbacks() {
    if (m_callbacks.empty()) return;
    for (MaterialCallback& callback : m_callbacks) {
        if (m_materials != nullptr) {
            Eva::EmMaterial* material = m_materials->GetMaterial(callback.material);
            if (material != nullptr) {
                material->UnregisterCallback(static_cast<Eva::EmMaterialCallbackId>(callback.id), callback.functor);
            }
        }
        if (callback.functor != nullptr) {
            delete callback.functor;
            callback.functor = nullptr;
        }
    }
    m_callbacks.clear();
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
