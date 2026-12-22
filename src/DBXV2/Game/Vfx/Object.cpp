// XG::Game::Vfx::Object
#include "XG/Heap.h"
#include <algorithm>
#include "Game/Vfx/Object.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmModel.h"
#include "Eva/EmMotion.h"
#include "Eva/EmObject.h"
#include "Game/Battle/FpfMath.h"
#include "Game/Common/DecalManager.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"

namespace XG {
namespace Game {
namespace Vfx {

static_assert(sizeof(Object) == 0x230, "Object size");
static_assert(sizeof(ObjectCompiledManager) == 0x40, "ObjectCompiledManager size");

struct GlobalPause1415681E0 {
    int IsStopped();  // sub_1403795a0
};

struct GlobalBattle1415681C0 {
    int IsActive();   // sub_140156310
    int GetFlagC0();  // XG::Game::Network::CLeaderboard::vf04 (0x140156190)
};

struct GlobalLobby1415886C8 {
    int GetFlag20();  // shared_vfunc_1402A6BB0 (0x1402a6bb0)
};

struct ObjectOwner {
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual EffectSfix32 GetMotionStep();     // [13] +0x68
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual int IsMotionSyncEnabled();        // [19] +0x98
    virtual short GetMotionStartFrame();      // [20] +0xa0
    virtual short GetMotionMaxFrame();        // [21] +0xa8
};

extern GlobalPause1415681E0* dat_1415681e0;
extern GlobalBattle1415681C0* dat_1415681c0;
extern GlobalLobby1415886C8* dat_1415886c8;

static inline float sfix32ToFloat(int value) {
    return static_cast<float>(value >> 16) + static_cast<float>(value & 0xffff) * (1.0f / 65536.0f);
}

static inline int isBattleFreeze() {
    GlobalBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() == 0) {
        return 1;
    }
    return 0;
}

static inline int isBattleActive() {
    GlobalBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr && battle->IsActive() != 0) {
        return 1;
    }
    return 0;
}

Object::Object()
    : m_object(nullptr),
      m_material(nullptr),
      m_texture(nullptr),
      m_compiled_index(0),
      m_motion_id(0),
      m_fix_frame(0),
      m_max_frame(0),
      m_color_cb(nullptr),
      m_decal_id(-1),
      m_alpha(1.0f) {
    memset(m_motions.data(), 0, sizeof(m_motions));
    std::fill(m_compiled_handles.begin(), m_compiled_handles.end(), 0xffffffffu);
}

Object::~Object() {
    if (m_color_cb != nullptr) {
        delete m_color_cb;
        m_color_cb = nullptr;
    }
    if (ObjectCompiledManager* mgr = ObjectCompiledManager::GetInstancePtr()) {
        for (int i = 0; i < 2; ++i) {
            mgr->ReleaseHandle(m_compiled_handles[i]);
            m_compiled_handles[i] = 0xffffffffu;
        }
    }
    DestroySelf();
}

void VfxObjectMaterialColorMCbFunctor::Call(Eva::EmDrawContext* context, Eva::EmMaterial*,
                                           Eva::EmMaterialCallbackId) {
    context->GetGDC()->SetPixelShaderConstantF(0x6b, m_color.data(), 1);
}

void Object::Create(const ObjectDesc* desc) {
    m_object = desc->m_object;
    m_material = desc->m_material;
    m_texture = desc->m_texture;
    m_motions[0] = desc->m_motions[0];
    m_motions[1] = desc->m_motions[1];
    InitFromDesc(reinterpret_cast<const LightDesc*>(desc));

    if (m_flags & 0x1000000) {
        if (Common::DecalManager* decal = Common::DecalManager::GetInstancePtr()) {
            Common::DecalManager::DCUParam param;
            param.id = 0;
            param.priority = 0;
            param.frustum_check = 1;
            *reinterpret_cast<Eva::EmVector*>(&param.user0) = m_matrix.Row(3);
            param.extent.x = m_object->GetBoundingRadius();
            m_decal_id = decal->CreateAddDecalControlUnit(param);

            Common::DecalManager::DecalMaterialRevertInfo revert_info;
            decal->SetupDecalMaterial(m_material, Common::DecalManager::DecalType_Carving, revert_info);
        }
    }

    if ((m_flags & 0x10000) && m_color_cb == nullptr) {
        m_color_cb = new (nullptr, -1, nullptr) VfxObjectMaterialColorMCbFunctor();
    }
}

void Object::InitPool(int max_nodes, int max_groups, int max_materials) {
    if (ObjectCompiledManager* mgr = ObjectCompiledManager::GetInstancePtr()) {
        for (int i = 0; i < 2; ++i) {
            m_compiled_handles[i] = mgr->Alloc(static_cast<unsigned int>(max_nodes),
                                               static_cast<unsigned int>(max_groups),
                                               static_cast<unsigned int>(max_materials));
        }
    }
}

void Object::Release() {
    m_object = nullptr;
    m_material = nullptr;
    m_texture = nullptr;
    m_motions[0] = nullptr;
    m_motions[1] = nullptr;
    m_motion_id = 0;
    m_fix_frame.value = 0;
    m_max_frame.value = 0;

    if (m_flags & 0x1000000) {
        if (Common::DecalManager* decal = Common::DecalManager::GetInstancePtr()) {
            decal->ReleaseDecalControlUnit(m_decal_id);
        }
    }
    m_unk1e0.clear();
}

Eva::EmObject* Object::GetEmObject() const {
    return m_object;
}

EffectSfix32 Object::vf12(void* owner, int id) {
    if (m_owner == owner && (id == -1 || m_id88 == id) && m_object != nullptr) {
        int max_frame = 0;
        if (m_flags & 1) {
            for (int i = 0; i < 2; ++i) {
                if (m_motions[i] != nullptr) {
                    EffectSfix32 start = GetLoopStart();
                    EffectSfix32 end = GetLoopEnd();
                    if (start.value == end.value) {
                        end.value = static_cast<int>(m_motions[i]->GetFixFrameCount()) - 0x10000;
                    }
                    if (max_frame < end.value) {
                        max_frame = end.value;
                    }
                }
            }
        } else {
            max_frame = m_max_frame.value;
        }
        return EffectSfix32(max_frame);
    }
    return EffectSfix32(-1);
}

EffectSfix32 Object::vf11(void* owner, int id) {
    if (m_owner == owner && (id == -1 || m_id88 == id) && m_object != nullptr) {
        return m_fix_frame;
    }
    return EffectSfix32(-1);
}

void Object::vf00() {
    DestroySelf();
}

void Object::vf02(void* arg) {
    Eva::EmDrawContext* context = static_cast<Eva::EmDrawContext*>(arg);
    if (m_object == nullptr) {
        return;
    }
    if (m_compiled_handles[m_compiled_index] == -1) {
        return;
    }
    if (vf15() == 0) {
        return;
    }
    if (Common::LightingInterface::GetInstancePtr() == nullptr) {
        return;
    }
    if (Common::GameRenderPass::IsRenderingEnable() == 0) {
        return;
    }

    Eva::EmShaderContext* shader_ctx = context->GetShaderContext();
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    gdc->PushPriority();

    if (m_flags & 0x40000) {
        gdc->SetPrioritySubScene(0xb);
        gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(4));
    } else if (m_flags & 0x4000000) {
        gdc->SetPrioritySubScene(0x20);
        gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    } else if (m_flags & 0x80000) {
        gdc->SetPrioritySubScene(0x23);
        gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    } else {
        gdc->SetPrioritySubScene(0x2e);
        gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    }

    float near_z;
    float far_z;
    shader_ctx->GetNearFar(near_z, far_z);
    gdc->SetPriorityUserDepth(m_depth15c, near_z, far_z);
    gdc->ApplyPriority();

    int prev_culling = 1;
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (m_flags & 0x20000) {
        prev_culling = context->GetFrustumCullingEnable(nullptr, nullptr);
    }
    scene->SetMrtGlare(context, Common::Scene::GLARE_TARGET_VFX);

    if (m_flags & 0x40000) {
        gdc->SetColorBufferMask(8);
        gdc->ApplyColorBufferMaskMrt(0);
    }

    Eva::EmMatrix saved_view;
    Eva::EmMatrix saved_proj;
    if (m_flags & 0x40000) {
        if (Common::Scene* sc = Common::Scene::GetInstancePtr()) {
            shader_ctx->GetViewMatrix(saved_view);
            shader_ctx->GetProjectionMatrix(saved_proj);
            Eva::EmMatrix grass_view;
            Eva::EmMatrix grass_proj;
            Common::GrassActionManager& grass = sc->GetGrassActionManager();
            grass.GetViewMatrix(grass_view);
            grass.GetProjectionMatrix(grass_proj);
            shader_ctx->SetViewMatrix(grass_view);
            shader_ctx->SetProjectionMatrix(grass_proj);
        }
    }

    if (m_flags & 0x40000) {
        context->SetMaterialEnable(0);
        context->SetMaterialContainer(nullptr);
        context->SetCommonMaterial(0x32);
        context->ApplyCommonMaterial(3);
    } else if (m_material != nullptr) {
        context->SetMaterialEnable(1);
        context->SetMaterialContainer(m_material);
    } else {
        context->SetMaterialEnable(0);
        context->SetMaterialContainer(nullptr);
    }

    if (m_texture != nullptr) {
        context->SetTextureEnable(1);
        context->SetTextureContainer(m_texture);
    } else {
        context->SetTextureEnable(0);
        context->SetTextureContainer(nullptr);
    }

    Eva::EmTuple elapsed;
    elapsed.v = _mm_setzero_ps();
    for (int i = 0; i < 2; ++i) {
        if (m_motions[i] != nullptr) {
            int max_frame = static_cast<int>(m_motions[i]->GetFixFrameCount()) - 0x10000;
            if (max_frame > 0) {
                elapsed.x = sfix32ToFloat(m_fix_frame.value) / sfix32ToFloat(max_frame);
                break;
            }
        }
    }
    shader_ctx->SetElapsedTime(elapsed);

    if (m_flags & 0x20000) {
        context->SetFrustumCullingEnable(0, nullptr, nullptr);
    } else {
        context->SetFrustumCullingEnable(1, nullptr, nullptr);
    }

    gdc->SetCullMode(static_cast<Eva::EmCullMode>(2));
    gdc->SetZBufferState(1, 1);

    if (m_color_cb != nullptr) {
        m_color_cb->SetColor(1.0f, 1.0f, 1.0f, m_alpha);
        for (int i = 0; i < m_material->GetSize(); ++i) {
            Eva::EmMaterial* mat = m_material->GetMaterial(i);
            if (mat != nullptr) {
                mat->GetContextParameter();
                mat->RegisterCallback(static_cast<Eva::EmMaterialCallbackId>(1), m_color_cb);
            }
        }
    }

    if (m_flags & 0x2000000) {
        Common::LightingInterface::GetInstancePtr()->Apply(context, 3, Eva::EmMathConst::vW, 0, 0);
    } else {
        Common::LightingInterface::GetInstancePtr()->Apply(context, 2, m_matrix.Row(3), 0, 0);
    }

    if (m_flags & 0x1000000) {
        if (Common::DecalManager* decal = Common::DecalManager::GetInstancePtr()) {
            decal->BeginDrawCarvingDecal(context, m_decal_id);
            const Eva::EmObjectCompiled* compiled = ObjectCompiledManager::GetBuffer(m_compiled_handles[m_compiled_index]);
            decal->DrawCarvingDecal(context, m_object, compiled, m_decal_id);
            decal->EndDrawCarvingDecal(context, m_decal_id);
        }
    } else {
        Eva::EmMatrix saved_base;
        m_object->GetBaseMatrix(saved_base);
        if (const Eva::EmObjectCompiled* compiled = ObjectCompiledManager::GetBuffer(m_compiled_handles[m_compiled_index])) {
            if (const Eva::EmMatrix* base = compiled->GetBaseMatrix()) {
                m_object->SetBaseMatrix(*base);
            }
            m_object->DrawCompiled(context, compiled, static_cast<Eva::EmObjectConfig::DrawMode>(0));
        }
        m_object->SetBaseMatrix(saved_base);
    }

    if (m_color_cb != nullptr) {
        for (int i = 0; i < m_material->GetSize(); ++i) {
            Eva::EmMaterial* mat = m_material->GetMaterial(i);
            if (mat != nullptr) {
                mat->GetContextParameter();
                mat->UnregisterCallback(static_cast<Eva::EmMaterialCallbackId>(1), m_color_cb);
            }
        }
    }

    if (m_flags & 0x40000) {
        shader_ctx->SetViewMatrix(saved_view);
        shader_ctx->SetProjectionMatrix(saved_proj);
    }
    if (m_flags & 0x40000) {
        gdc->SetColorBufferMask(0xf);
        gdc->ApplyColorBufferMaskMrt(0);
    }
    scene->SetMrtGlare(context, Common::Scene::GLARE_TARGET_NONE);
    if (m_flags & 0x20000) {
        context->SetFrustumCullingEnable(prev_culling, nullptr, nullptr);
    }
    gdc->PopPriority();
}

void Object::DebugDraw(Eva::EmDrawContext* context) {
    if (m_object == nullptr || vf19(0xc) == 0) {
        return;
    }

    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    gdc->SetPrioritySubScene(0x2e);
    gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xc));
    gdc->ApplyPriority();

    context->SetMaterialEnable(0);
    context->SetMaterialContainer(nullptr);
    context->SetCommonMaterial(0xb);
    context->SetTextureEnable(0);
    context->SetTextureContainer(nullptr);
    gdc->SetCullMode(static_cast<Eva::EmCullMode>(2));
    gdc->SetZBufferState(1, 1);

    if (vf19(4) != 0) {
        context->GetGeDevice()->SetFillMode(2);
        if (const Eva::EmObjectCompiled* compiled = ObjectCompiledManager::GetBuffer(m_compiled_handles[m_compiled_index])) {
            m_object->DrawCompiled(context, compiled, static_cast<Eva::EmObjectConfig::DrawMode>(0));
        }
        context->GetGeDevice()->SetFillMode(3);
    }

    if (vf19(8) != 0) {
        ObjectBoundingTraverser traverser(context);
        m_object->Traverse(&traverser);
    }
}

void Object::SetMotion(unsigned int id, const EffectSfix32& frame) {
    int max_frame = 0;
    for (int i = 0; i < 2; ++i) {
        if (m_motions[i] != nullptr) {
            unsigned int count = static_cast<unsigned int>(m_motions[i]->GetIdCount());
            m_motions[i]->SetId(id < count ? id : 0);
            m_motions[i]->SetFixFrame(static_cast<unsigned int>(frame.value));
            if (max_frame < static_cast<int>(m_motions[i]->GetFixFrameCount())) {
                max_frame = static_cast<int>(m_motions[i]->GetFixFrameCount()) + 0x10000;
            }
        }
    }
    m_motion_id = id;
    m_fix_frame = frame;
    m_max_frame.value = max_frame;
}

void Object::vf21(const Eva::EmMatrix& matrix, int) {
    if (m_object != nullptr) {
        m_object->SetBaseMatrix(matrix);
    }
}

void Object::vf27(float alpha) {
    m_alpha = alpha;
}

void Object::Update() {
    Effect::Update();
    if (vf14() != 0 || m_object == nullptr || m_compiled_handles[m_compiled_index] == 0xffffffffu ||
        IsPaused() != 0 || dat_1415681e0->IsStopped() != 0) {
        return;
    }

    GlobalBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr) {
        if (battle->IsActive() != 0 && battle->GetFlagC0() == 0) {
            return;
        }
        if (battle->IsActive() != 0) {
            goto skip_flip;
        }
    }
    if (dat_1415886c8 == nullptr || dat_1415886c8->GetFlag20() == 0) {
        m_compiled_index = (m_compiled_index + 1) % 2;
    }
skip_flip:

    if (vf23() != nullptr && static_cast<ObjectOwner*>(vf23())->IsMotionSyncEnabled() != 0) {
        if (vf23() != nullptr && static_cast<ObjectOwner*>(vf23())->IsMotionSyncEnabled() != 0 &&
            isBattleActive() == 0) {
            EffectSfix32 step = static_cast<ObjectOwner*>(vf23())->GetMotionStep();
            m_fix_frame.value += step.value;
            for (int i = 0; i < 2; ++i) {
                if (m_motions[i] != nullptr) {
                    m_motions[i]->SetId(static_cast<int>(m_motion_id));
                    int max_frame = static_cast<int>(static_cast<ObjectOwner*>(vf23())->GetMotionMaxFrame()) << 16;
                    if (m_max_frame.value != max_frame) {
                        int start_frame = static_cast<int>(static_cast<ObjectOwner*>(vf23())->GetMotionStartFrame()) << 16;
                        m_fix_frame.value = start_frame;
                        m_max_frame.value = max_frame;
                    } else if (step.value >= 0) {
                        if (m_fix_frame.value > m_max_frame.value) {
                            m_fix_frame.value = m_max_frame.value;
                        }
                    } else {
                        if (m_fix_frame.value < m_max_frame.value) {
                            m_fix_frame.value = m_max_frame.value;
                        }
                    }
                    m_motions[i]->SetFixFrame(static_cast<unsigned int>(m_fix_frame.value));
                }
            }
        }
    } else if (m_max_frame.value > 0 && isBattleActive() == 0) {
        m_fix_frame.value += m_speed;
        for (int i = 0; i < 2; ++i) {
            if (m_motions[i] != nullptr) {
                m_motions[i]->SetId(static_cast<int>(m_motion_id));
                if (m_flags & 1) {
                    EffectSfix32 start = GetLoopStart();
                    EffectSfix32 end = GetLoopEnd();
                    if (start.value == end.value) {
                        end.value = static_cast<int>(m_motions[i]->GetFixFrameCount()) - 0x10000;
                    }
                    while (m_fix_frame.value >= end.value) {
                        int range = end.value - start.value;
                        if (range == 0) {
                            break;
                        }
                        m_fix_frame.value -= range;
                    }
                } else {
                    if (m_fix_frame.value >= static_cast<int>(m_motions[i]->GetFixFrameCount()) + 0x10000) {
                        continue;
                    }
                }
                m_motions[i]->SetFixFrame(static_cast<unsigned int>(m_fix_frame.value));
            }
        }
        if (m_fix_frame.value >= m_max_frame.value) {
            Release();
            return;
        }
    }

    if (vf15() == 0) {
        return;
    }

    for (int i = 0; i < 2; ++i) {
        if (m_motions[i] != nullptr) {
            m_motions[i]->Calculate(static_cast<Eva::EmMotionConfig::CalcFlag>(0));
            m_object->AssignMotion(m_motions[i], static_cast<Eva::EmObjectConfig::MotionMode>(0));
        }
    }

    m_object->Calculate();
    m_object->Compile();

    bool frozen = (battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() != 0) ||
                  (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0);
    if (!frozen || ((m_flagsA4 & 2) != 0 && m_entry->m_pad04 == 3)) {
        if (Eva::EmObjectCompiled* compiled = ObjectCompiledManager::GetBuffer(m_compiled_handles[m_compiled_index])) {
            compiled->Copy(m_object->GetCompiled(0), 0x3f);
        }
    }

    if (m_flags & 0x1000000) {
        if (Common::DecalManager* decal = Common::DecalManager::GetInstancePtr()) {
            Common::DecalManager::DCUParam param;
            decal->GetDecalControlUnitParam(param, m_decal_id);
            *reinterpret_cast<Eva::EmVector*>(&param.user0) = m_matrix.Row(3);
            param.extent.x = m_object->GetBoundingRadius();
            decal->UpdateDecalControlUnitParam(m_decal_id, param);
        }
    }

    if (m_callback != nullptr) {
        m_callback->OnUpdate(this, m_owner);
    }
}

void ObjectBoundingTraverser::VisitMeshGroup(Eva::EmMeshGroup* mesh_group, const Eva::EmObjectCompiledPair* pair) {
    Eva::EmShaderContext* shader_ctx = m_context->GetShaderContext();
    Eva::EmGeDeviceContext* gdc = m_context->GetGeDeviceContext();
    const Eva::EmMeshGroupShared* shared = mesh_group->GetSharedData();
    const Eva::EmObjectCompiled* cur = pair->first;
    const Eva::EMG_BOUNDING* bounding = shared->GetBounding();
    Eva::EmVector center;
    center = *reinterpret_cast<const Eva::EmVector*>(bounding);

    if (cur->GetPaletteMatrixEnable() == 0) {
        Eva::EmMatrix world;
        shader_ctx->GetWorldMatrix(world);
        __m128 vx = _mm_set_ps1(center.x);
        __m128 vy = _mm_set_ps1(center.y);
        __m128 vz = _mm_set_ps1(center.z);
        __m128 transformed = _mm_add_ps(_mm_mul_ps(vy, world.r[1]), _mm_mul_ps(vx, world.r[0]));
        transformed = _mm_add_ps(transformed, _mm_mul_ps(vz, world.r[2]));
        transformed = _mm_add_ps(transformed, world.r[3]);
        center.v = transformed;
        shader_ctx->SetWorldMatrix(Eva::EmMathConst::mIdentity);
        shader_ctx->SetWorldMatrixPrev(Eva::EmMathConst::mIdentity);
    }

    Eva::EmPriorityPass prev_pass = gdc->GetPriorityPass();
    gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xc));
    gdc->ApplyPriority();

    Eva::EmDrawUtil::SetShader(m_context, Eva::EMDU_VERTEX_PC);
    Eva::EmDrawUtil::SetVertexDeclaration(m_context, Eva::EMDU_VERTEX_PC);
    Eva::EmDrawUtil::ApplyMatrix(m_context, 1, nullptr);
    Eva::EmDrawUtil::DrawSphereBase(m_context, center, bounding->box.radius, 0xff00ffff, 0x14);

    gdc->SetPriorityPass(prev_pass);
    gdc->ApplyPriority();
}

void ObjectBoundingTraverser::VisitModel(Eva::EmModel* model, const Eva::EmObjectCompiledPair* pair) {
    Eva::EmShaderContext* shader_ctx = m_context->GetShaderContext();
    const Eva::EmModelShared* shared = model->GetSharedData();
    const Eva::EmObjectCompiled* cur = pair->first;
    const Eva::EmObjectCompiled* prev = pair->second;

    if (cur->GetPaletteMatrixEnable() == 0) {
        Eva::EmMatrix* cur_locals = cur->GetLocalMatrixList();
        Eva::EmMatrix* prev_locals = prev->GetLocalMatrixList();
        int node_index = shared->GetNodeIndex();

        {
            const Eva::EmMatrix* base = cur->GetBaseMatrix();
            Eva::EmMatrix tmp = cur_locals[node_index];
            Eva::EmMatrix mat = *Battle::PostMultiplyMatrix(&tmp, base);
            shader_ctx->SetWorldMatrix(mat);
        }
        {
            const Eva::EmMatrix* base = prev->GetBaseMatrix();
            Eva::EmMatrix tmp = prev_locals[node_index];
            Eva::EmMatrix mat = *Battle::PostMultiplyMatrix(&tmp, base);
            shader_ctx->SetWorldMatrixPrev(mat);
        }
    }
}

void ObjectBoundingTraverser::VisitModelGroup(Eva::EmModelGroup*, const Eva::EmObjectCompiledPair* pair) {
    Eva::EmShaderContext* shader_ctx = m_context->GetShaderContext();
    const Eva::EmObjectCompiled* cur = pair->first;
    const Eva::EmObjectCompiled* prev = pair->second;
    int skinning = 0;

    if (cur->GetPaletteMatrixEnable() != 0) {
        shader_ctx->SetWorldMatrix(*cur->GetBaseMatrix());
        shader_ctx->SetWorldMatrixPrev(*prev->GetBaseMatrix());
        skinning = 1;
    }
    shader_ctx->SetSkinningEnable(skinning, 0);
}

ObjectCompiledManager::ObjectCompiledManager() {
    m_buffers.reserve(0x100);
}

unsigned int ObjectCompiledManager::Alloc(unsigned int max_nodes, unsigned int max_groups, unsigned int max_materials) {
    if (m_free_indices.empty()) {
        Eva::EmObjectCompiled* compiled = Eva::EmObjectCompiled::Instantiate(
            nullptr, -1, nullptr, max_nodes, max_groups, max_materials, nullptr);
        m_buffers.push_back(compiled);
        return static_cast<unsigned int>(m_buffers.size()) - 1;
    }

    unsigned int index = m_free_indices.front();
    Eva::EmObjectCompiled*& slot = m_buffers[index];
    if (slot != nullptr) {
        slot->Uninstantiate();
        slot = nullptr;
    }
    slot = Eva::EmObjectCompiled::Instantiate(
        nullptr, -1, nullptr, max_nodes, max_groups, max_materials, nullptr);
    m_free_indices.pop_front();
    return index;
}

void ObjectCompiledManager::ReleaseHandle(const unsigned int& handle) {
    if (handle != 0xffffffffu) {
        m_pending_release.emplace_back(handle);
    }
}

void ObjectCompiledManager::Flush() {
    for (std::list<unsigned int>::iterator it = m_pending_release.begin(), end = m_pending_release.end();
         it != end; ++it) {
        unsigned int index = *it;
        Eva::EmObjectCompiled*& slot = m_buffers[index];
        if (slot != nullptr) {
            slot->Uninstantiate();
            slot = nullptr;
        }
        m_free_indices.push_back(index);
    }
    m_pending_release.clear();
}

Eva::EmObjectCompiled* ObjectCompiledManager::Get(const unsigned int& handle) const {
    if (handle == 0xffffffffu) {
        return nullptr;
    }
    return m_buffers[handle];
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
