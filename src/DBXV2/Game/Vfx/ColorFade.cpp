#include "Game/Vfx/ColorFade.h"
#include "Eva/EmDrawContext.h"
#include "Eva/IEmColorFadeEngine.h"
#include "Job/Functor.h"

namespace XG {
namespace Game {
namespace Vfx {

static_assert(sizeof(Effect) == 0x190, "Effect size");
static_assert(sizeof(ColorFade) == 0x1b0, "ColorFade size");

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

ColorFade::ColorFade()
    : m_engine(nullptr),
      m_effect(nullptr),
      m_elapsed(0) {}

ColorFade::~ColorFade() {
    Destroy();
}

void ColorFade::Create(const ColorFadeDesc* desc) {
    m_engine = desc->m_engine;
    m_effect = desc->m_effect;
    InitFromDesc(reinterpret_cast<const LightDesc*>(desc));
    m_elapsed.value = 0;
    RegisterJob(m_queue, this, &ColorFade::JobUpdate, nullptr);
}

void ColorFade::Release() {
    if (m_effect != nullptr) {
        m_effect->Stop();
        m_engine->RemoveEffect(m_effect);
        m_effect = nullptr;
    }
}

void ColorFade::vf00() {
    Destroy();
}

void ColorFade::vf25() {
    if (m_effect != nullptr) {
        m_effect->Stop();
    }
}

int ColorFade::IsActive() const {
    return m_effect != nullptr ? (m_effect->IsFinished() == 0 ? 1 : 0) : 0;
}

void ColorFade::vf02(void* arg) {
    if (m_effect != nullptr) {
        m_effect->Draw(static_cast<Eva::EmDrawContext*>(arg));
    }
}

void ColorFade::vf20(void* a, void* b) {
    Clear();
    Effect::vf20(a, b);
    if (IsActive() != 0) {
        RegisterJob(m_queue, this, &ColorFade::JobUpdate, nullptr);
    }
}

void ColorFade::Update() {
    Effect::Update();
    if (vf14() != 0 || m_effect == nullptr || IsPaused() != 0 || dat_1415681e0->IsStopped() != 0) {
        return;
    }
    GlobalBattle1415681C0* battle = dat_1415681c0;
    if (battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() == 0) {
        return;
    }
    if ((battle != nullptr && battle->IsActive() != 0 && battle->GetFlagC0() != 0) ||
        (dat_1415886c8 != nullptr && dat_1415886c8->GetFlag20() != 0)) {
        m_effect->SetDelta(0.0f);
    } else {
        m_elapsed += EffectSfix32(m_speed);
        int v = m_speed;
        m_effect->SetDelta(static_cast<float>(v & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(v >> 16));
    }
    m_effect->Update();
    if (m_effect->IsFinished() != 0) {
        Release();
    }
    if (m_owner == nullptr) {
        Release();
        return;
    }
    if (m_callback != nullptr) {
        m_callback->OnUpdate(this, m_owner);
    }
}

void ColorFade::JobUpdate(Job::HandlePrefix* handle) {
    Eva::EmDrawContext* ctx = Eva::EmDraw::GetInstance()->GetContext(handle->GetContextId());
    Update();
    vf02(ctx);
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
