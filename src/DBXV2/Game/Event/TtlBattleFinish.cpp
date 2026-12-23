#include "Game/Event/TtlBattleFinish.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/TtlSoundUtil.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

int Func086CB0();  // 0x140086cb0, not read

namespace Battle {

void MobSetHitstopFlash(Mob* mob, float frames);  // 0x1400d5390, a private function of Mob

}  // namespace Battle

namespace Event {

enum { PHASE_NEXT = 20, PHASE_NEXT_OTHER = 25 };
enum { TEXT_DECISION = 5, TEXT_RESULT = 7 };
enum { CUE_RESULT = 0x65 };
enum { ACTION_RESULT = 50 };
enum { POSE_TIME = 2000 };  // milliseconds

IPhase* TtlBattleFinish::Create(int mode) {
    return XG_NEW TtlBattleFinish();
}

inline TtlBattleFinish::~TtlBattleFinish() {
    if (TtlBattleSystem* system = g_1415681c0) {
        int mobs[] = {0, 6};
        for (int i = 0; i < sizeof(mobs) / sizeof(mobs[0]); ++i) {
            if (Battle::Mob* mob = system->GetMob(mobs[i])) {
                Battle::MobSetHitstopFlash(mob, -1.0f);
            }
        }
    }
}

void TtlBattleFinish::Finish() {
    if (Battle::Mob* mob = g_1415681c0->GetMob(0)) {
        Battle::MobSetHitstopFlash(mob, -1.0f);
    }
    if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->Func1B7ED0();
}

int TtlBattleFinish::GetNextPhase() {
    return Func086CB0() ? PHASE_NEXT_OTHER : PHASE_NEXT;
}

void TtlBattleFinish::StateFadeIn() {
    if (!Singleton<Common::ScrFade>::GetInstancePtr()->IsFadeInFinished()) return;
    if (m_show_decision) {
        SetState(&TtlBattleFinish::StateDecision);
    } else {
        StateResult();
    }
}

void TtlBattleFinish::StateDecision() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        Battle::TtlHudAnnounce& announce = scene->m_announce;
        if (GetPrevCount() == 0) announce.Show(TEXT_DECISION + (m_result != 0), -1);
        if (announce.IsBusy()) return;
    }
    SetState(&TtlBattleFinish::StateResult);
}

void TtlBattleFinish::StateResult() {
    Common::FadeTitleSound(0);
    Menu::sub_1408a4a70(CUE_RESULT + (m_result != 0));
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        scene->m_announce.Show(TEXT_RESULT + (m_result != 0), -1);
    }
    if (Battle::Mob* mob = g_1415681c0->GetMob(0)) {
        Battle::PlayFigureAction(mob, ACTION_RESULT + (m_result != 0));
        mob->ChangeState(0);
    }
    SetState(&TtlBattleFinish::StateWaitAnnounce);
}

void TtlBattleFinish::StateWaitAnnounce() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        if (scene->m_announce.IsBusy() == 1) return;
    }
    SetState(&TtlBattleFinish::StatePose);
}

void TtlBattleFinish::StatePose() {
    if (GetElapsed() <= POSE_TIME) return;
    if (Battle::Mob* mob = g_1415681c0->GetMob(0)) {
        Battle::MobSetHitstopFlash(mob, -1.0f);
        Battle::MobSetHitstopFlash(mob, Common::GetRenderFrameRate() * 10000.0f);
    }
    Common::ScrFade* fade = Singleton<Common::ScrFade>::GetInstancePtr();
    Common::ScrFade::Color color;
    color.rgba = 0xff000000;
    fade->SetColor(color);
    fade->SetEnable(1);
    fade->SetDuration(15.0f);
    fade->StartFadeOut();
    SetState(&TtlBattleFinish::StateFadeOut);
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
