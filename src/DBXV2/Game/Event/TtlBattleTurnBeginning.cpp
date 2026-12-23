#include "Game/Event/TtlBattleTurnBeginning.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/TtlCommonTimer.h"
#include "Game/Common/TtlSoundUtil.h"
#include "Game/Vfx/TtlVfxUtil.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

void Func873350(int camera, const CameraFixed& blend);  // 0x140873350
void Func873550(Mob* mob);                              // 0x140873550
void Func873640(const Eva::EmVector* position);         // 0x140873640
void Func8737F0(int unk0);                              // 0x1408737f0

}  // namespace Battle

namespace Vfx {

extern TtlVfxUtil* g_14158f3a8;

}  // namespace Vfx

namespace Event {

struct TtlTutorial {
    void Func89B650();  // 0x14089b650
};
extern TtlTutorial* g_141581438;

struct TtlUnk14158f3b0 {
    void Func89CBD0();  // 0x14089cbd0
};
extern TtlUnk14158f3b0* g_14158f3b0;

void Func89B1E0();                             // 0x14089b1e0
int Func89E560();                              // 0x14089e560
int Func89E590();                              // 0x14089e590
int Func89E970();                              // 0x14089e970
void Func8A4840(int unk0, int unk1, int unk2);  // 0x1408a4840

enum { SKILL_NO_SECOND_ACTION = 26 };
enum { VFX_TEAM = 45, VFX_TEAM_BURST = 53 };

// Times in updates.
static int s_burst_time = 1;
static int s_team_time = 60;

IPhase* TtlBattleTurnBeginning::Create(int mode) {
    return XG_NEW TtlBattleTurnBeginning();
}

inline TtlBattleTurnBeginning::TtlBattleTurnBeginning() : m_finished(0) {
    Func89E560();
    SetState(nullptr);
}

void TtlBattleTurnBeginning::Start() {
    TtlBattleLogic* logic = g_141581440;
    if (!logic->Func918710()) g_141581440->Func43410(Func89E970());
    if (logic->Func918F00(5)) {
        TtlBattleLogic* rules = g_141581440;
        rules->GetTeam(0)->Func90CE60(100, 0);
        rules->GetTeam(1)->Func90CE60(100, 0);
    }
    {
        const Common::TtlFigureAction::Table& table = Common::TtlFigureAction::SingleProc::GetTable();
        int time;
        if (logic->GetSide() == 1) {
            time = table.m_unk328;
        } else {
            time = table.m_unk324;
        }
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->Reset();
        Singleton<Common::TtlCommonTimer>::GetInstancePtr()->SetDuration(time);
    }
    if (!logic->Func918710()) {
        Func89F810(1);
        if (Singleton<Battle::CameraManager>::GetInstancePtr() != nullptr) {
            Battle::Func873350(2, Battle::CameraFixed(0));
            Battle::Func873640(&Eva::EmMathConst::vW);
            Battle::Func873550(g_1415681c0->GetMob(0));
            Battle::Func8737F0(0);
        }
        Func89D5C0(1, 0);
        g_1415681c0->Func1580E0(0);
        Func89F2B0(0, 1);
        Func89F2B0(6, 1);
        float light = Common::TtlFigureAction::SingleProc::GetTable().m_unk2f0;
        Func8A2B10(light, light * 0.6f, light * 0.8f);
        TtlBattleSystem* system = g_1415681c0;
        int mobs[] = {0, 6};
        for (int i = 0; i < 2; ++i) {
            int index = mobs[i];
            if (logic->GetFigure(index)->Func90A360()) {
                if (Battle::Mob* mob = system->GetMob(index)) {
                    // m_flags54, private there
                    reinterpret_cast<unsigned int*>(mob)[0x54 / sizeof(unsigned int)] &= ~0x30;
                    mob->PlayAction(0);
                }
            }
        }
    }
    g_141581440->Func91A710();
    std::deque<TtlEventAction> actions = g_141581440->TakeActions();
    m_first_actions.clear();
    m_second_actions.clear();
    for (const TtlEventAction& action : actions) {
        if (action.m_kind == 0) {
            m_first_actions.push_back(action);
        } else {
            m_second_actions.push_back(action);
        }
    }
    Func89B1E0();
    if (!logic->Func918710()) {
        Singleton<Common::ScrFade>::GetInstancePtr()->StartFadeIn();
        SetState(&TtlBattleTurnBeginning::StateFadeIn);
    } else {
        SetState(&TtlBattleTurnBeginning::StateAnnounceTurn);
    }
}

void TtlBattleTurnBeginning::Finish() { SetState(nullptr); }

void TtlBattleTurnBeginning::End() {
    SetState(nullptr);
    m_finished = 1;
}

void TtlBattleTurnBeginning::StateFadeIn() {
    if (!Singleton<Common::ScrFade>::GetInstancePtr()->IsFadeInFinished()) return;
    if (Func89E590()) {
        if (TtlTutorial* tutorial = g_141581438) tutorial->Func89B650();
    }
    SetState(&TtlBattleTurnBeginning::StateAnnounce);
}

void TtlBattleTurnBeginning::StateAnnounce() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        Battle::TtlHudAnnounce* announce = &scene->m_announce;
        if (GetPrevCount() == 0) announce->Show(0, -1);
        if (announce->IsBusy()) return;
    }
    Func8A4840(2, 0, 0);
    SetState(&TtlBattleTurnBeginning::StateAnnounceTurn);
}

void TtlBattleTurnBeginning::StateAnnounceTurn() {
    TtlBattleScene* scene = g_1415681c0->m_scene;
    if (scene != nullptr) {
        if (GetPrevCount() == 0) {
            scene->m_announce.Show(1, -1);
            scene->Func1B91B0(1, 1);
            scene->m_turn.Func8961E0(0);
            scene->m_turn.Func8963F0();
            g_14158f3b0->Func89CBD0();
        }
        if (scene->m_announce.IsBusy()) return;
    }
    int hint = 0;
    if (scene != nullptr) hint = scene->m_hint.Func87FC80();
    if (hint) {
        SetState(&TtlBattleTurnBeginning::StateHint);
    } else if (!g_141581440->Func918710()) {
        SetState(&TtlBattleTurnBeginning::StateWait);
    } else {
        SetState(&TtlBattleTurnBeginning::StateBeginActions);
    }
}

void TtlBattleTurnBeginning::StateHint() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        if (scene->m_hint.IsFinished()) {
            if (!g_141581440->Func918710()) {
                SetState(&TtlBattleTurnBeginning::StateWait);
            } else {
                SetState(&TtlBattleTurnBeginning::StateBeginActions);
            }
        }
    }
}

void TtlBattleTurnBeginning::StateWait() {
    if (IsWaitOver(GetPrevCount(), 0)) SetState(&TtlBattleTurnBeginning::StateWaitActions);
}

void TtlBattleTurnBeginning::StateWaitActions() {
    if (IsWaitOver(GetPrevCount(), 1)) SetState(&TtlBattleTurnBeginning::StateBeginActions);
}

void TtlBattleTurnBeginning::StateBeginActions() {
    if (!m_first_actions.empty() || !m_second_actions.empty()) ShowActions(1, 0);
    StateNextAction();
}

void TtlBattleTurnBeginning::StateNextAction() {
    if (!m_second_actions.empty()) {
        for (auto it = m_second_actions.begin(); it != m_second_actions.end();) {
            TtlBattleLogic* logic = g_141581440;
            TtlFigure* figure = logic->GetFigure(it->m_mob);
            if (figure->HasSkill(SKILL_NO_SECOND_ACTION)) {
                it = m_second_actions.erase(it);
            } else {
                ++it;
            }
        }
    }
    if (!m_first_actions.empty()) {
        SetState(&TtlBattleTurnBeginning::StateFirstActions);
    } else if (!m_second_actions.empty()) {
        SetState(&TtlBattleTurnBeginning::StateSecondActions);
    } else {
        g_141581440->Func91B3D0();
        TtlBattleLogic* logic = g_141581440;
        if (logic->GetTeam(0)->Func90D000()) m_teams.push_back(0);
        if (logic->GetTeam(1)->Func90D000()) m_teams.push_back(1);
        ShowActions(0, 1);
        SetState(&TtlBattleTurnBeginning::StateAnnounceTeams);
    }
}

void TtlBattleTurnBeginning::StateFirstActions() {
    if (GetPrevCount() == 0) {
        const TtlEventAction& action = m_first_actions.front();
        m_player.Start(action, 0, 1, m_first_actions.size() == 1,
                       m_first_actions.size() == 1 && !m_second_actions.empty());
    } else {
        m_player.Update();
        if (m_player.IsFinished()) {
            m_first_actions.pop_front();
            SetState(&TtlBattleTurnBeginning::StateNextAction);
        }
    }
}

void TtlBattleTurnBeginning::StateSecondActions() {
    if (GetPrevCount() == 0) {
        m_player.Start(m_second_actions.front(), 0, 0, 0, 0);
    } else {
        m_player.Update();
        if (m_player.IsFinished()) {
            m_second_actions.pop_front();
            SetState(&TtlBattleTurnBeginning::StateNextAction);
        }
    }
}

void TtlBattleTurnBeginning::StateAnnounceTeams() {
    if (m_teams.empty()) {
        End();
        return;
    }
    if (GetPrevCount() == 0) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_announce.Show(10, -1);
    } else {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) {
            if (scene->m_announce.IsBusy()) return;
        }
        SetState(&TtlBattleTurnBeginning::StateNextTeam);
    }
}

void TtlBattleTurnBeginning::StateNextTeam() {
    if (m_teams.empty()) {
        End();
    } else {
        SetState(&TtlBattleTurnBeginning::StateTeam);
    }
}

void TtlBattleTurnBeginning::StateTeam() {
    int end_time = s_burst_time + s_team_time;
    int team = m_teams.front();
    int place = team == 0 ? 7 : 19;
    if (GetPrevCount() == 0) {
        Eva::EmVector position;
        position = GetPlacePosition(place);
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->Play(team + VFX_TEAM, 4, 1);
        vfx->SetPosition(team + VFX_TEAM, position);
    } else if (GetPrevCount() == s_burst_time) {
        Eva::EmVector position;
        position = GetPlacePosition(place);
        Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
        vfx->Play(team + VFX_TEAM_BURST, 1);
        vfx->SetPosition(team + VFX_TEAM_BURST, position);
        Menu::sub_1408a4a70(0x37);
    } else if (GetPrevCount() == end_time) {
        m_teams.pop_front();
        if (m_teams.empty()) {
            SetState(&TtlBattleTurnBeginning::StateTeamsEnd);
        } else {
            SetState(&TtlBattleTurnBeginning::StateNextTeam);
        }
    }
}

void TtlBattleTurnBeginning::StateTeamsEnd() {
    TtlBattleLogic* logic = g_141581440;
    if (logic->Func433D0() && logic->Func918710() == 2) {
        SetState(&TtlBattleTurnBeginning::StateWaitEnd);
    } else {
        End();
    }
}

void TtlBattleTurnBeginning::StateWaitEnd() {
    if (IsWaitOver(GetPrevCount(), 9)) End();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
