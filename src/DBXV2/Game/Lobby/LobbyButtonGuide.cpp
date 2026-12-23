#include "Game/Lobby/LobbyButtonGuide.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Menu/ButtonGuide.h"

namespace XG {
namespace Game {
namespace Lobby {

namespace {
const float kHideFrames = 23.0f;
}

LobbyButtonGuide::LobbyButtonGuide()
    : m_kind50(0), m_guide58(nullptr), m_hide_time60(0.0f), m_is_idle64(1) {
    m_guide58 = new (nullptr, -1, nullptr) Menu::ButtonGuide();
    SetState(&LobbyButtonGuide::StateIdle);
}

inline LobbyButtonGuide::~LobbyButtonGuide() {
    if (m_guide58) {
        delete m_guide58;
        m_guide58 = nullptr;
    }
}

void LobbyButtonGuide::vf02(Eva::EmDrawContext* context) {
    if (m_guide58) m_guide58->vf11(context);
}

void LobbyButtonGuide::Hide() {
    m_guide58->SetGuide(0, 0, 0);
    m_hide_time60 = 0.0f;
    SetState(&LobbyButtonGuide::StateHide);
}

void LobbyButtonGuide::StateHide() {
    m_hide_time60 += Common::GetFrameDelta();
    if (m_hide_time60 >= kHideFrames) {
        m_is_idle64 = 1;
        SetState(&LobbyButtonGuide::StateIdle);
    }
}

void LobbyButtonGuide::StateLoad() {
    if (!m_guide58->vf07()) return;
    const int guide = s_guides[m_kind50];
    if (guide == 0) {
        m_is_idle64 = 1;
        SetState(&LobbyButtonGuide::StateIdle);
    } else {
        m_guide58->SetGuide(guide, 0, 0);
        SetState(s_states[m_kind50]);
    }
}

void LobbyButtonGuide::Show(int kind) {
    m_kind50 = kind;
    m_is_idle64 = 0;
    SetState(&LobbyButtonGuide::StateLoad);
}

void LobbyButtonGuide::vf01(float elapsed) {
    if (!m_guide58) return;
    m_guide58->vf09(elapsed);
    Update();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
