#include "Game/Event/TtlQuestInitialize.h"
#include "Game/Menu/LoadNormal.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/ScrFade.h"
#include "Game/Event/Title.h"
#include "Game/Event/TtlBattleCommon.h"
#include "Game/Quest/CastConductor.h"
#include "Game/Quest/QuestPlayerInfomation.h"
#include "XG/Heap.h"

void sub_14001f580(int unk0);  // folded, empty

namespace XG {
namespace Game {
namespace Event {

namespace {

// View of the quest system. GUESS: the names of the methods without an
// address; they follow the parts of the quest that the first call asks.
struct InitQuest {
    void sub_14080be60(int mode);
    int sub_14080f150();   // the resources are ready
    int sub_14080f190();   // the objects of the manager are ready
    int sub_14080f1c0();   // the placed objects are ready
    void sub_14080fa00();
    void sub_14080fb60();
    void sub_14080fbd0();
    void sub_140810080();
    void sub_140812b40();
    int sub_140813160();   // the members are there

    unsigned char m_unk000[0x960];
    Quest::CastConductor* m_casts;  // +0x960
};

enum { SUB_SCENE_ALL = 0x2a, HUD_PARTS = 3, SECTION_LOAD = 0x17, FLAG_HOLDS_PLACE = 0x20 };

}  // namespace

extern InitQuest* g_1415681b8;

inline void TtlQuestInitialize::Release() {
    if (m_step != STEP_CLOSE) {
        if (g_1415681b8 != nullptr) g_1415681b8->sub_14080be60(0);
    }
    if (m_load != nullptr) {
        delete m_load;
        m_load = nullptr;
    }
}

IPhase* TtlQuestInitialize::Create(int mode) {
    return XG_NEW TtlQuestInitialize();
}

void TtlQuestInitialize::Finish() {
    Release();
}

void TtlQuestInitialize::StateStage() {
    TtlBattleSystem* system = g_1415681c0;
    if (system != nullptr) {
        InitQuest* quest = g_1415681b8;
        if (quest != nullptr) {
            if (system->m_loading_stage != 0) return;
            if (quest->m_casts != nullptr) {
                if (Quest::Cast::EventCast* host = quest->m_casts->GetHost()) host->SetStage(system->m_current_stage);
            }
            Battle::CameraManager* camera = Singleton<Battle::CameraManager>::GetInstancePtr();
            if (camera != nullptr) {
                camera->Reset();
                camera->RemoveFlags(2);
            }
            quest->sub_14080fa00();
        }
    }
    m_step = STEP_OBJECTS;
}

void TtlQuestInitialize::StateObjects() {
    InitQuest* quest = g_1415681b8;
    if (quest != nullptr) {
        if (!quest->sub_14080f1c0()) return;
        quest->sub_14080fb60();
    }
    m_step = STEP_RESOURCES;
}

void TtlQuestInitialize::StateResources() {
    InitQuest* quest = g_1415681b8;
    if (quest != nullptr) {
        if (!quest->sub_14080f150()) return;
        quest->sub_14080fbd0();
    }
    m_step = STEP_MANAGER;
}

void TtlQuestInitialize::StateManager() {
    InitQuest* quest = g_1415681b8;
    if (quest != nullptr) {
        if (!quest->sub_14080f190()) return;
        quest->sub_140812b40();
        quest->sub_140810080();
    }
    m_step = STEP_CLOSE;
}

void TtlQuestInitialize::StateWaitCasts() {
    TtlBattleSystem* system = g_1415681c0;
    if (system != nullptr) {
        InitQuest* quest = g_1415681b8;
        if (quest != nullptr) {
            if (system->IsWaiting()) return;
            if (!quest->sub_140813160()) return;
            system->SetValueC8(0);
            for (int i = 0; i < Quest::GetPlayerCount(); ++i) {
                if (quest->m_casts != nullptr && i >= 0 && i < Quest::GetPlayerCount()) {
                    Quest::Cast::EventCast* cast = quest->m_casts->GetByTeam(i);
                    if (cast != nullptr && (cast->m_flagWord2f8 & FLAG_HOLDS_PLACE)) {
                        cast->vf18();
                        cast->SetAction(1, 2);
                    }
                }
            }
        }
    }
    m_step = STEP_2;
}

void TtlQuestInitialize::StateClear() {
    TtlBattleSystem* system = g_1415681c0;
    if (system != nullptr) {
        if (m_load != nullptr && !m_load->vf07()) return;
        Battle::CameraManager* camera = Singleton<Battle::CameraManager>::GetInstancePtr();
        if (camera != nullptr) camera->SetCamera(0, Battle::CameraFixed(0));
        for (int i = 0; i < TtlBattleSystem::kMobCount; ++i) {
            if (system->GetMob(i) != nullptr) {
                system->SetupMob(i);
                system->ActivateMob(i);
            }
        }
        ResetFigureScales();
    }
    m_step = STEP_WAIT_CASTS;
}

void TtlQuestInitialize::Start() {
    if (m_load != nullptr) {
        delete m_load;
        m_load = nullptr;
    }
    m_load = XG_NEW Menu::LoadNormal(2);
    if (g_1415681c0 != nullptr && g_1415681c0->m_scene != nullptr) g_1415681c0->m_scene->Func1B4240(HUD_PARTS);
    Common::ScrFade* fade = Singleton<Common::ScrFade>::GetInstancePtr();
    if (fade != nullptr) {
        fade->SetSubScene(SUB_SCENE_ALL);
        Common::ScrFade::Color color;
        color.rgba = 0xff000000;
        fade->SetColor(color);
        fade->SetDuration(0.1f);
        fade->StartFadeOut();
    }
    sub_14001f580(1);
    Sound::StopBankType(1, 1000);
    m_step = STEP_CLEAR;
}

void TtlQuestInitialize::Update() {
    float frame = Common::GetFrameDelta();
    switch (m_step) {
        case STEP_CLEAR: StateClear(); break;
        case STEP_WAIT_CASTS: StateWaitCasts(); break;
        case STEP_2: vf09(); break;
        case STEP_STAGE: StateStage(); break;
        case STEP_OBJECTS: StateObjects(); break;
        case STEP_RESOURCES: StateResources(); break;
        case STEP_MANAGER: StateManager(); break;
        case STEP_CLOSE:
            if (m_load != nullptr && !m_load->IsSuspended()) {
                m_load->Menu::Load::vf21();
            } else {
                m_finished = 1;
            }
            break;
    }
    if (m_load != nullptr) {
        m_load->vf09(frame);
        m_load->SubmitDraw(Common::JobManager::GetInstancePtr()->GetSection(SECTION_LOAD));
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
