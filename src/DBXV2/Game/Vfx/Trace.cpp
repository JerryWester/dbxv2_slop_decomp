#include "Game/Vfx/Trace.h"
#include "Eva/EmDrawContext.h"
#include "Eva/IEmTraceEngine.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "Job/Functor.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;

namespace Game {
namespace Vfx {

static_assert(sizeof(Trace) == 0x1c0, "Trace size");

struct GlobalPause1415681E0 {
    int IsStopped();  // sub_1403795a0
};

struct GlobalBattle1415681C0 {
    int IsActive();   // sub_140156310
    int GetFlagC0();  // XG::Game::Network::CLeaderboard::vf04 (0x140156190)
};

struct GlobalLobby1415886C8 {
    int GetFlag20();  // shared_vfunc_1402A6BB0
};

struct GlobalVfxManager141568368 {
    const Eva::EmCamera* GetCamera();  // sub_140963d40
};

extern GlobalPause1415681E0* dat_1415681e0;
extern GlobalBattle1415681C0* dat_1415681c0;
extern GlobalLobby1415886C8* dat_1415886c8;
extern GlobalVfxManager141568368* dat_141568368;

Trace::Trace()
    : m_engine(nullptr),
      m_trace(nullptr),
      m_material(nullptr),
      m_texture(nullptr),
      m_elapsed(0) {}

Trace::~Trace() {
    Destroy();
}

void Trace::Create(const TraceDesc* desc) {
    m_engine = desc->m_engine;
    m_trace = desc->m_trace;
    m_material = desc->m_material;
    m_texture = desc->m_texture;
    InitFromDesc(reinterpret_cast<const LightDesc*>(desc));
    m_elapsed.value = 0;
    RegisterJob(m_queue, this, reinterpret_cast<void (Trace::*)(Job::HandlePrefix*)>(&Trace::Update), nullptr);
    RegisterJob(m_draw_queue, this, &Trace::JobDraw, nullptr);
}

void Trace::Release() {
    if (m_trace != nullptr) {
        m_engine->RemoveTrace(m_trace);
        m_trace = nullptr;
    }
}

void Trace::vf25() {
    Effect::vf25();
    if (m_trace != nullptr) {
        m_engine->StopTrace(m_trace);
    }
}

int Trace::IsActive() const {
    return m_trace != nullptr ? (m_trace->IsFinished() == 0 ? 1 : 0) : 0;
}

void Trace::vf02(void* arg) {
    if (m_trace == nullptr || vf15() == 0 || Common::GameRenderPass::IsRenderingEnable() == 0) {
        return;
    }
    Eva::EmDrawContext* ctx = static_cast<Eva::EmDrawContext*>(arg);
    Eva::EmShaderContext* shader = ctx->GetShaderContext();
    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    Common::Scene* scene = Common::Scene::GetInstancePtr();

    shader->SetWorldMatrix(m_trace->GetWorldMatrix());
    scene->SetMrtGlare(ctx, Common::Scene::GLARE_TARGET_VFX);

    if (m_material != nullptr) {
        ctx->SetMaterialEnable(1);
        ctx->SetMaterialContainer(m_material);
    } else {
        ctx->SetMaterialEnable(0);
        ctx->SetMaterialContainer(nullptr);
    }

    if (m_texture != nullptr) {
        ctx->SetTextureEnable(1);
        ctx->SetTextureContainer(m_texture);
    } else {
        ctx->SetTextureEnable(0);
        ctx->SetTextureContainer(nullptr);
    }

    Eva::EmTuple elapsed;
    elapsed.v = _mm_setzero_ps();
    if (m_trace->GetDuration() != 0) {
        int raw = m_elapsed.value;
        float t = static_cast<float>(raw & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(raw >> 16);
        elapsed.x = t / static_cast<float>(m_trace->GetDuration());
    }
    shader->SetElapsedTime(elapsed);

    device->SetCullMode(static_cast<Eva::EmCullMode>(0));
    device->SetZBufferState(1, 1);

    Common::LightingInterface::GetInstancePtr()->Apply(ctx, 2, m_matrix.Row(3), 0, 0);
    m_engine->DrawTrace(m_trace, ctx);

    scene->SetMrtGlare(ctx, Common::Scene::GLARE_TARGET_NONE);
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
}

void Trace::DebugDraw(Eva::EmDrawContext* context) {
    if (m_trace == nullptr) {
        return;
    }
    Eva::EmShaderContext* shader = context->GetShaderContext();
    if (vf19(4) != 0) {
        shader->SetWorldMatrix(Eva::EmMathConst::mIdentity);
        m_engine->DebugDrawTrace(m_trace, context, 3, 0);
    }
}

void Trace::vf21(const Eva::EmMatrix& matrix, int flag) {
    if (flag != 0 && m_trace != nullptr) {
        m_trace->SetMatrix(matrix);
    }
}

void Trace::vf20(void* a, void* b) {
    Clear();
    Effect::vf20(a, b);
    if (IsActive() != 0) {
        RegisterJob(m_queue, this, reinterpret_cast<void (Trace::*)(Job::HandlePrefix*)>(&Trace::Update), nullptr);
        RegisterJob(m_draw_queue, this, &Trace::JobDraw, nullptr);
    }
}

void Trace::Update() {
    Effect::Update();
    if (vf14() != 0 || m_trace == nullptr || IsPaused() != 0 || dat_1415681e0->IsStopped() != 0) {
        return;
    }
    GlobalBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() == 0) {
        return;
    }
    if ((battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() != 0) ||
        (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0)) {
        m_trace->SetDelta(0.0f);
    } else {
        m_elapsed += EffectSfix32(m_speed);
        int v = m_speed;
        m_trace->SetDelta(static_cast<float>(v & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(v >> 16));
    }
    const Eva::EmCamera* cam = nullptr;
    if (dat_141568368 != nullptr) {
        cam = dat_141568368->GetCamera();
    }
    m_engine->UpdateTrace(m_trace, cam);
    if (m_trace->IsFinished() != 0) {
        Release();
        return;
    }
    if (m_callback != nullptr) {
        m_callback->OnUpdate(this, m_owner);
    }
}

void Trace::JobDraw(Job::HandlePrefix* handle) {
    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(handle->GetContextId());
    Eva::EmShaderContext* shader = ctx->GetShaderContext();
    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();
    float near_z;
    float far_z;
    shader->GetNearFar(near_z, far_z);
    device->PushPriority();
    device->SetPrioritySubScene(0x2e);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->SetPriorityUserDepth(m_depth15c, near_z, far_z);
    device->ApplyPriority();
    vf02(ctx);
    device->PopPriority();
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
