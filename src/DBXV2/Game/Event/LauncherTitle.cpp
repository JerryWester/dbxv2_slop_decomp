#include "Game/Event/LauncherTitle.h"
#include "Game/Common/ScrFade.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"

namespace XG {
namespace Game {
namespace Event {

struct LogoScene {
    void Func4F60C0(int value);  // sub_1404f60c0
};
extern LogoScene* g_141568300;
extern Common::ScrFade* g_141568230;
extern Sound::System* g_1415681f0;

void sub_140828650(int arg);

enum { kUpdateQueue = 0x13, kDrawQueue = 0x17, kFadeSubScene = 0x2e, kBgmReleaseMs = 1000 };
static const float kFadeFrames = 60.0f;

void LauncherTitle::Start() {
    m_menu10.sub_1402c75d0(kUpdateQueue);
    m_menu10.SubmitDrawJob(kDrawQueue, 0);
    if (g_141568300 != nullptr) g_141568300->Func4F60C0(0);
    Common::ScrFade* fade = g_141568230;
    fade->Stop();
    fade->SetEnable(0);
    m_state310 = &LauncherTitle::sub_1403a21c0;
}

void LauncherTitle::Update() { (this->*m_state310)(); }

int LauncherTitle::IsFinished() {
    if (m_menu10.GetResult() && (GetNextPhase() != kPhaseWithFade || m_is_faded318) &&
        m_state310 == &LauncherTitle::StateIdle) {
        return 1;
    }
    return 0;
}

void LauncherTitle::StateFadeOut() {
    Common::ScrFade* fade = g_141568230;
    fade->SetSubScene(kFadeSubScene);
    Common::ScrFade::Color color;
    color.rgba = 0xff000000;
    fade->SetColor(color);
    fade->SetAlphaFloat(1.0f);
    fade->SetDuration(kFadeFrames);
    fade->StartFadeOut();
    fade->SetEnable(1);
    m_state310 = &LauncherTitle::StateWaitFadeOut;
}

void LauncherTitle::StateWaitFadeOut() {
    if (g_141568230->IsFadeOutFinished()) {
        sub_140828650(0);
        m_is_faded318 = 1;
        m_state310 = &LauncherTitle::StateStopBgm;
    }
}

void LauncherTitle::StateStopBgm() {
    if (m_bgm320 != nullptr) m_bgm320->StopWithReleaseTime(kBgmReleaseMs);
    m_state310 = &LauncherTitle::StateWaitBgm;
}

void LauncherTitle::StateWaitBgm() {
    if (g_1415681f0->AreAllHandlesStopped()) {
        Menu::sub_140363bf0(m_bgm320);
        m_bgm320 = nullptr;
        m_state310 = &LauncherTitle::StateIdle;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
