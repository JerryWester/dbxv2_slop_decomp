#include "Game/Vfx/Particle.h"
#include "Eva/EmDrawContext.h"
#include "Eva/IEmParticleEngine.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Job/Functor.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;

namespace Game {
namespace Common {
int IsDoubleRateEnabled();
int IsLastFrameworkFrame();
}  // namespace Common

namespace Vfx {

static_assert(sizeof(Particle) == 0x1b0, "Particle size");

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

extern GlobalPause1415681E0* dat_1415681e0;
extern GlobalBattle1415681C0* dat_1415681c0;
extern GlobalLobby1415886C8* dat_1415886c8;

Particle::Particle()
    : m_engine(nullptr),
      m_particle(nullptr),
      m_material(nullptr),
      m_texture(nullptr) {}

Particle::~Particle() {
    Destroy();
}

void Particle::Create(const ParticleDesc* desc) {
    m_engine = desc->m_engine;
    m_particle = desc->m_particle;
    m_material = desc->m_material;
    m_texture = desc->m_texture;
    InitFromDesc(reinterpret_cast<const LightDesc*>(desc));
    RegisterJob(m_queue, this, &Particle::JobUpdate, nullptr);
}

void Particle::Release() {
    if (m_particle != nullptr) {
        m_engine->RemoveParticle(m_particle);
        m_particle = nullptr;
    }
}

void Particle::vf21(const Eva::EmMatrix& matrix, int flag) {
    if (m_particle != nullptr) {
        m_particle->SetMatrix(&matrix, flag);
    }
}

void Particle::vf25() {
    Effect::vf25();
    if (m_particle != nullptr) {
        m_engine->StopParticle(m_particle);
    }
}

int Particle::IsActive() const {
    return m_particle != nullptr ? (m_particle->IsFinished() == 0 ? 1 : 0) : 0;
}

void Particle::vf02(void* arg) {
    if (m_particle == nullptr || vf15() == 0 || Common::GameRenderPass::IsRenderingEnable() == 0) {
        return;
    }
    Eva::EmDrawContext* ctx = static_cast<Eva::EmDrawContext*>(arg);
    Eva::EmShaderContext* shader = ctx->GetShaderContext();
    Eva::EmGeDeviceContext* device = ctx->GetGeDeviceContext();

    shader->SetWorldMatrix(Eva::EmMathConst::mIdentity);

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

    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->SetZBufferState(1, 1);

    Common::LightingInterface::GetInstancePtr()->Apply(ctx, 2, m_matrix.Row(3), 0, 0);
    m_engine->DrawParticle(m_particle, ctx);
}

void Particle::DebugDraw(Eva::EmDrawContext* context) {
    if (m_particle == nullptr) {
        return;
    }
    Eva::EmShaderContext* shader = context->GetShaderContext();
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    shader->SetWorldMatrix(Eva::EmMathConst::mIdentity);
    if (vf19(4) != 0) {
        m_engine->DebugDrawParticle(m_particle, context);
    }
    device->SetZBufferState(1, 1);
}

void Particle::vf20(void* a, void* b) {
    Clear();
    Effect::vf20(a, b);
    if (IsActive() != 0) {
        RegisterJob(m_queue, this, &Particle::JobUpdate, nullptr);
    }
}

void Particle::Update() {
    Effect::Update();
    if (vf14() != 0 || m_particle == nullptr || IsPaused() != 0 || dat_1415681e0->IsStopped() != 0) {
        return;
    }
    GlobalBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() == 0) {
        return;
    }
    if ((battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() != 0) ||
        (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0)) {
        m_particle->SetDelta(0.0f);
    } else {
        int v = m_speed;
        m_particle->SetDelta(static_cast<float>(v & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(v >> 16));
    }
    m_engine->UpdateParticle(m_particle);
    if (m_particle->IsFinished() != 0) {
        Release();
        return;
    }
    if (m_callback != nullptr) {
        m_callback->OnUpdate(this, m_owner);
    }
}

void Particle::vf26() {
    Effect::vf26();
    if (m_particle != nullptr) {
        unsigned int flags = m_particle->GetFlags();
        if (vf15() != 0) {
            flags &= ~1u;
        } else {
            flags |= 1u;
        }
        m_particle->SetFlags(flags);
    }
}

void Particle::JobUpdate(Job::HandlePrefix*) {
    if (Common::IsDoubleRateEnabled() != 0 && Common::IsLastFrameworkFrame() == 0) {
        return;
    }
    Update();
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
