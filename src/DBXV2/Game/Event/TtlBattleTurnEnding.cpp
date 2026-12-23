#include "Game/Event/TtlBattleTurnEnding.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/ScrFade.h"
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

void Func89E520(int mob);         // 0x14089e520
int Func8A2630(int model);        // 0x1408a2630
int Func8A2750(int model);        // 0x1408a2750

enum { SKILL_NO_SECOND_ACTION = 26 };
enum { VFX_REMOVE = 47 };
enum { PHASE_NEXT = 11, PHASE_DECIDED = 19 };

// Times in updates.
static int s_vfx_time = 30;

IPhase* TtlBattleTurnEnding::Create(int mode) {
    return XG_NEW TtlBattleTurnEnding();
}

inline TtlBattleTurnEnding::TtlBattleTurnEnding() : m_finished(0), m_acted(0) {
    SetState(nullptr);
}

void TtlBattleTurnEnding::Start() {
    Func89F810(1);
    TtlBattleLogic* logic = g_141581440;
    if (Singleton<Battle::CameraManager>::GetInstancePtr() != nullptr) {
        Battle::Func873350(2, Battle::CameraFixed(0));
        Battle::Func873640(&Eva::EmMathConst::vW);
        Battle::Func873550(g_1415681c0->GetMob(0));
        Battle::Func8737F0(0);
    }
    m_acted = 0;
    Func89D5C0(1, 0);
    g_1415681c0->Func1580E0(0);
    Func89F2B0(0, 1);
    Func89F2B0(6, 1);
    float light = Common::TtlFigureAction::Table::Get().m_unk2f0;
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
    Singleton<Common::ScrFade>::GetInstancePtr()->StartFadeIn();
    SetState(&TtlBattleTurnEnding::StateFadeIn);
}

int TtlBattleTurnEnding::GetNextPhase() {
    return g_141581440->Func919490() ? PHASE_DECIDED : PHASE_NEXT;
}

// Asks for the actions at the end of the turn, by kind.
void TtlBattleTurnEnding::CollectActions() {
    m_first_actions.clear();
    m_second_actions.clear();
    std::deque<TtlEventAction> actions;
    g_141581440->CollectActions(8, &actions);
    for (const TtlEventAction& action : actions) {
        if (action.m_kind == 0) {
            m_first_actions.push_back(action);
        } else {
            m_second_actions.push_back(action);
        }
    }
}

void TtlBattleTurnEnding::StateFadeIn() {
    if (!Singleton<Common::ScrFade>::GetInstancePtr()->IsFadeInFinished()) return;
    TtlBattleLogic* logic = g_141581440;
    m_removed.clear();
    for (TtlFigure& figure : logic->GetAllFigures()) {
        if (figure.Func90A360() && figure.Func90A410() && !figure.Func90A1F0() && figure.GetPlace() != -1) {
            m_removed.push_back(figure.GetMob());
        }
    }
    CollectActions();
    if (!m_removed.empty()) {
        SetState(&TtlBattleTurnEnding::StateRemoveFigures);
    } else {
        SetState(&TtlBattleTurnEnding::StateBeginActions);
    }
}

void TtlBattleTurnEnding::StateRemoveFigures() {
    static int s_remove_time = s_vfx_time + 30;
    static int s_end_time = s_remove_time + 30;
    if (GetPrevCount() == s_vfx_time) {
        TtlBattleLogic* logic = g_141581440;
        int i = 0;
        for (int mob : m_removed) {
            TtlFigure* figure = logic->GetFigure(mob);
            Vfx::TtlVfxUtil* vfx = Vfx::g_14158f3a8;
            vfx->Play(VFX_REMOVE + i, 1);
            Eva::EmVector position;
            position = GetPlacePosition(figure->GetPlace());
            vfx->SetPosition(VFX_REMOVE + i, position);
            ++i;
        }
        Menu::sub_1408a4a70(0x28);
    } else if (GetPrevCount() == s_remove_time) {
        TtlBattleSystem* system = g_1415681c0;
        for (int index : m_removed) {
            if (Battle::Mob* mob = system->GetMob(index)) {
                mob->vf63();
                Func89E520(index);
            }
        }
    } else if (GetPrevCount() == s_end_time) {
        SetState(&TtlBattleTurnEnding::StateBeginActions);
    }
}

void TtlBattleTurnEnding::StateBeginActions() {
    if (!m_first_actions.empty() || !m_second_actions.empty()) ShowActions(1, 0);
    StateNextAction();
}

void TtlBattleTurnEnding::StateNextAction() {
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
        m_acted = 1;
        SetState(&TtlBattleTurnEnding::StateFirstActions);
    } else if (!m_second_actions.empty()) {
        m_acted = 1;
        SetState(&TtlBattleTurnEnding::StateSecondActions);
    } else {
        g_141581440->Func91B380();
        ShowActions(0, 1);
        SetState(&TtlBattleTurnEnding::StateActionsEnd);
    }
}

void TtlBattleTurnEnding::StateFirstActions() {
    if (GetPrevCount() == 0) {
        const TtlEventAction& action = m_first_actions.front();
        m_player.Start(action, 8, 1, m_first_actions.size() == 1,
                       m_first_actions.size() == 1 && !m_second_actions.empty());
    } else {
        m_player.Update();
        if (m_player.IsFinished()) {
            m_first_actions.pop_front();
            SetState(&TtlBattleTurnEnding::StateNextAction);
        }
    }
}

void TtlBattleTurnEnding::StateSecondActions() {
    if (GetPrevCount() == 0) {
        m_player.Start(m_second_actions.front(), 8, 0, 0, 0);
    } else {
        m_player.Update();
        if (m_player.IsFinished()) {
            m_second_actions.pop_front();
            SetState(&TtlBattleTurnEnding::StateNextAction);
        }
    }
}

void TtlBattleTurnEnding::StateActionsEnd() {
    TtlBattleLogic* logic = g_141581440;
    if (GetPrevCount() == 0) {
        int model = g_1415681c0->GetMob(6)->GetStats().m_model0c;
        int moved = Func8A2750(model) || Func8A2630(model);
        if (m_acted && moved && Singleton<Battle::CameraManager>::GetInstancePtr() != nullptr) {
            Battle::Func873350(2, Battle::CameraFixed(0));
            Battle::Func873640(&Eva::EmMathConst::vW);
            Battle::Func873550(g_1415681c0->GetMob(0));
            Battle::Func8737F0(0);
        }
    }
    if (logic->Func919490()) {
        if (TtlBattleScene* scene = g_1415681c0->m_scene) scene->m_announce.Show(4, -1);
        SetState(&TtlBattleTurnEnding::StateAnnounce);
    } else {
        End();
    }
}

void TtlBattleTurnEnding::StateAnnounce() {
    if (TtlBattleScene* scene = g_1415681c0->m_scene) {
        if (scene->m_announce.IsBusy()) return;
    }
    End();
}

void TtlBattleTurnEnding::Finish() { SetState(nullptr); }

void TtlBattleTurnEnding::End() {
    SetState(nullptr);
    m_finished = 1;
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
