#include "XG/Heap.h"
#include "Game/Event/TtlPhaseMain.h"
#include "Game/Battle/NetworkErrorManager.h"
#include "Game/Common/CmnCharaResource.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Scene.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {

namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity,
                     void* listener, void* forward, float maximum, int first,
                     int category, int slot);
}

namespace Event {

extern Battle::NetworkErrorManager* g_141580d00;

int TtlPhaseMain::GetNextPhase() {
    switch (m_result) {
        case RESULT_2:
            return 12;
        case RESULT_3:
            return 26;
        case RESULT_4:
            return 27;
        default:
            return 12;
    }
}

void TtlPhaseMain::EnterOpen() {
    m_step = STEP_OPEN;
    TtlBattleSystem* system = g_1415681c0;
    system->m_flags |= TtlBattleSystem::FLAG_20;
    for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
        system->SetupMob(i);
        system->ActivateMob(i);
    }
    system->m_scene->Func1B4240(3);
    if (m_load != nullptr) m_load->Menu::Load::vf21();
    system->m_fade.SetTime(system->m_fade_time);
}

void TtlPhaseMain::UpdateOpen(float delta) {
    float frame = Common::GetFrameDelta();
    if (m_load != nullptr) {
        m_load->vf09(frame);
        Job::ISection* section = Common::JobManager::GetInstancePtr()->GetSection(0x17);
        m_load->SubmitDraw(section);
    }
    TtlBattleSystem* system = g_1415681c0;
    if (system->IsWaiting() || !(system->m_flags & TtlBattleSystem::FLAG_READY)) return;
    if (system->m_scene != nullptr) {
        system->m_scene->Func1B4240(0x800);
        system->m_scene->Func1B8430(1, 0);
    }
    if (!(m_flags & FLAG_OPENED)) m_flags |= FLAG_OPENED;
    if (m_load != nullptr) {
        if (!m_load->IsSuspended()) return;
        if (m_load != nullptr) {
            delete m_load;
            m_load = nullptr;
        }
    }
    Sound::CreateAndPlayCue(0x1f, 10, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    Func906500(delta);
    EnterBattle();
}

void TtlPhaseMain::UpdateLoad(float delta) {
    TtlBattleSystem* system = g_1415681c0;
    float frame = Common::GetFrameDelta();
    if (m_load != nullptr) {
        m_load->vf09(frame);
        Job::ISection* section = Common::JobManager::GetInstancePtr()->GetSection(0x17);
        m_load->SubmitDraw(section);
    }
    if (m_errors_stopped == 0 && (system->m_flags & TtlBattleSystem::FLAG_CONNECTED)) {
        g_141580d00->Stop();
        m_errors_stopped = 1;
    }
    if (!(system->m_flags & TtlBattleSystem::FLAG_LOADED)) return;
    if (!g_141581440->GetCharaResource()->IsLoaded()) return;
    if (!g_141581440->Func918AB0()->IsReady()) return;
    if (m_load != nullptr) {
        m_load->Menu::Load::vf21();
        if (!m_load->IsSuspended()) return;
        if (m_load != nullptr) {
            delete m_load;
            m_load = nullptr;
        }
        Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
        Common::HUDCharaEdgeParam edge;
        scene->GetHUDCharaEdge(edge);
        edge.enable = 0;
        scene->SetHUDCharaEdge(edge);
    }
    EnterOpen();
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
