#include "Game/Battle/Core/MainSystem.h"
#include "Game/Common/Message/TextDrawManager.h"  // before windows.h, which defines "interface"
#include "Eva/EmMath.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/SceneCtrl.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Battle/StageGate.h"
#include "Game/Battle/StageGateTable.h"
#include "Game/Common/CharaImage.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneResourceManager.h"
#include "Game/Common/ScrFade.h"
#include "Game/Quest/AreaChange.h"
#include "Job/Functor.h"
#include "Job/Helper.h"
#include "XG/MapWorld.h"
#include "XG/TimeBase.h"
#include <vector>

namespace XG {

extern std::vector<MapWorld*> g_141587a58;  // the loaded stages

namespace Game {
namespace Battle {
namespace Core {

// GUESS: all names in the views below; they hold what the stage change needs.
struct ChangeStage {
    struct Part98 {
        void sub_140273dd0();
    };
    int sub_140269c50();             // whether the stage is set up
    int sub_140269c90();             // whether it is still busy
    void sub_140269fd0(int stage);
    void sub_14026a9e0(void* world, int arg);
    void sub_14026b430();

    unsigned char m_unknown000[0x98];
    Part98* m_part98;
    unsigned char m_unknown0a0[0x928 - 0xa0];
    int m_id928;
};
struct ChangeSounds {
    void sub_1401726f0();
    int sub_140172760();
    void sub_140172910();
    void sub_140172960();
    void sub_1401736f0();
    void sub_140173740(int stage);
    void sub_140173a90();
    void sub_140173ba0();
    void sub_140173bd0();
};
extern ChangeSounds* g_14157fa70;
struct ChangeParts {
    void sub_140170a90();
    int sub_140170b10();
    void sub_140170b70();
    void sub_140170ec0();
    void sub_140170f90();
};
struct ChangeVfx {
    void sub_1409639d0(int arg);
    int sub_140964350();
    int sub_140964390();
    void sub_1409644b0(int kind, int index, int arg3, int arg4, int arg5);
    void sub_1409648b0(int kind, int index, bool arg3);
};
extern ChangeVfx* dat_141568368;
struct ChangePe {
    void Reset();           // 0x14079c2f0
    int IsLoaded() const;   // 0x14079c370
    void Load();            // 0x14079c390
    void CreateRuntime();   // 0x14079c4e0
};
extern ChangePe* g_14157f980;
struct ChangeNet {
    void sub_1401a1c70(int stage);
    int sub_1401a2680();
    void sub_1401a2a10(int stage);
    void sub_1401a3580();
};
struct ChangeAura {
    void sub_140102810();

    unsigned char m_unknown00[0xc];
    int m_value0c;
};
struct ChangeQuestMap {
    void sub_1407e2900();
    void sub_1407e2990();
    int sub_1407e3610();
    int sub_1407e3650();
    int sub_1407e3760();
    int sub_1407e3810();
    void sub_1407e4040(int stage);
};
struct ChangeTalk {
    void sub_140803350();
    void sub_1408034d0();
};
struct ChangeQuest940 {
    void sub_140803b20();
};
struct ChangeQuestStages {
    short m_stages[16];  // or -1
};
struct ChangeQuestData {
    const ChangeQuestStages* GetDatac4();  // 0x1407fc250
};
struct ChangeQuest {
    void sub_14080be40();
    void sub_14080db20();
    ChangeQuestData* sub_14080dbc0();
    void sub_14080ed10();
    int sub_14080f150();
    int sub_14080f190();
    void sub_14080fd50();
    void sub_14080fd80(int stage);
    void sub_140810e70();
    void sub_140812590(int flag, int on);
    void sub_140812670(int stage);
    void sub_140812a90();
    Mob* sub_140813f80(int index);

    unsigned char m_unknown000[0xb0];
    int m_valueb0;
    unsigned char m_unknown0b4[0x908 - 0xb4];
    Quest::AreaChange* m_area908;
    unsigned char m_unknown910[0x920 - 0x910];
    ChangeTalk* m_talk920;
    unsigned char m_unknown928[0x940 - 0x928];
    ChangeQuest940* m_part940;
    unsigned char m_unknown948[0x960 - 0x948];
    ChangeQuestMap* m_map960;
};
extern ChangeQuest* dat_1415681b8;

int sub_140086cb0();              // whether the GBB mode is on, not read
void sub_1401a5560(int arg);
int sub_1403f7800();
int sub_140816c90();              // whether a quest runs
int sub_140817260();
int sub_140819690();

#define STAGE (reinterpret_cast<ChangeStage*>(m_stage4a68))
#define GATES (reinterpret_cast<StageGateTable*>(&m_sub6f38))
#define PARTS (reinterpret_cast<ChangeParts*>(&m_sub37b8))
#define NET (reinterpret_cast<ChangeNet*>(&m_subd5e0))

#define ADD_JOB(section, method, target)                                                                                             \
    GetJobs()->RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section)), this,     \
                           &MainSystem::method, target)

#define NEXT_JOB(section, method)               \
    {                                           \
        MonitorLock lock(m_monitor);            \
        ADD_JOB(section, method, nullptr);      \
        GetJobs()->Remove(job);                 \
    }

// GUESS: an inlined member of Mob. Empties one of its nine lists.
inline void ClearList(Mob* mob, int index) {
    std::vector<void*>* lists = reinterpret_cast<std::vector<void*>*>(reinterpret_cast<unsigned char*>(mob) + 0x18a0);
    if (index >= 0 && index < 9) lists[index].clear();
}

// The jobs that change the stage of a battle, in their order. Each one waits,
// then starts the next one and removes itself.

void MainSystem::JobStageBegin(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (sub_140086cb0() && quest->m_map960 != nullptr && quest->m_map960->sub_1407e3650()) return;
    m_value6f28 = 1;
    m_loading6f2c = 1;
    if (sub_140816c90()) {
        if (quest->m_map960 != nullptr) quest->m_map960->sub_1407e2990();
        for (int i = 0; i < 14; ++i) {
            Mob* mob = quest->sub_140813f80(i);
            if (mob != nullptr) *reinterpret_cast<int*>(*reinterpret_cast<unsigned char**>(reinterpret_cast<unsigned char*>(mob) + 0x11a8) + 0xd0) = 0;
        }
    }
    NEXT_JOB(2, JobStageWait);
}

void MainSystem::JobStageWait(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (sub_140086cb0() && quest->m_map960 != nullptr && quest->m_map960->sub_1407e3610()) return;
    NEXT_JOB(2, JobStageRelease);
}

void MainSystem::JobStageRelease(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (STAGE->m_part98 != nullptr) STAGE->m_part98->sub_140273dd0();
    g_14157fa70->sub_140173ba0();
    g_14157fa70->sub_140173bd0();
    if (m_session7c.Func092800()) g_14157fa70->sub_140173a90();
    PARTS->sub_140170a90();
    if (quest->m_part940 != nullptr) quest->m_part940->sub_140803b20();
    quest->sub_14080db20();
    ChangeVfx* vfx = dat_141568368;
    if (sub_1403f7800() && m_session7c.m_kind0c == 42) vfx->sub_1409648b0(0, 5, true);
    vfx->sub_1409648b0(1, m_session7c.m_kind0c, true);
    vfx->sub_1409648b0(11, m_session7c.m_kind0c, true);
    dat_141568368->sub_1409639d0(-1);
    Shot::Manager::GetInstancePtr()->DestroyRuntimes();
    g_14157f980->Reset();
    if (quest->m_area908 != nullptr && (m_changeKind6f30 == 2 || m_changeKind6f30 == 4)) quest->m_area908->PlayEffect(0);
    if (Func155F70()) NET->sub_1401a3580();
    m_changeTimecbb8 = GetTimeBaseCount();
    if (dat_1415681b8 != nullptr) dat_1415681b8->sub_140810e70();
    for (int i = 0; i < 14; ++i) {
        if (GetMob(i) == nullptr) continue;
        m_players3a58[i]->SetControl(0);
        Shot::Manager::GetInstancePtr()->Update(m_players3a58[i], 1);
        for (int j = 0; j < 9; ++j) ClearList(m_players3a58[i], j);
        if (m_players3a58[i]->GetOwned() != nullptr) m_players3a58[i]->vf35();
        if (m_players3a58[i]->GetBody() != nullptr) m_players3a58[i]->GetBody()->vf34(nullptr);
    }
    m_camera4ac8 = CameraManager::GetInstancePtr()->GetIndex(nullptr);
    CameraManager::GetInstancePtr()->SetCamera(2, CameraFixed(0));
    CameraManager::GetInstancePtr()->SetCamera(0, CameraFixed(0));
    Finish(0);
    m_flags24 |= 0x100;
    Hit::GetInstancePtr()->DisconnectHavok();
    if (m_charaImage4ab0 != nullptr) reinterpret_cast<Common::CharaImage*>(m_charaImage4ab0)->ClearCache();
    SceneCtrl* scene = SceneCtrl::GetInstancePtr();
    scene->Update();
    scene->ReleaseStage();
    DeleteLeft(nullptr);
    STAGE->sub_14026b430();
    MonitorLock lock(m_monitor);
    if (m_changeJobcbc0 != nullptr) {
        GetJobs()->Remove(m_changeJobcbc0);
        m_changeJobcbc0 = nullptr;
    }
    if (m_changeJobcbc8 != nullptr) {
        GetJobs()->Remove(m_changeJobcbc8);
        m_changeJobcbc8 = nullptr;
    }
    m_changeJobcbc0 = ADD_JOB(18, Job16CFA0, nullptr);
    m_changeJobcbc8 = ADD_JOB(21, Job16CFD0, nullptr);
    ADD_JOB(2, JobStageSelect, nullptr);
    GetJobs()->Remove(job);
}

void MainSystem::JobStageSelect(Job::HandlePrefix* job) {
    m_session7c.m_kind0c = m_stage6f20;
    STAGE->sub_140269fd0(m_stage6f20);
    NEXT_JOB(2, JobStageRequest);
}

void MainSystem::JobStageRequest(Job::HandlePrefix* job) {
    if (STAGE->sub_140269c90()) return;
    int stage = m_session7c.m_kind0c;
    SceneCtrl::GetInstancePtr()->RequestStage(&stage);
    if (m_resources4a98 != nullptr) {
        Common::SceneResourceManager::LoadParameter parameter;
        parameter.type = Common::SceneResourceManager::TYPE_ENV_TOON;
        parameter.index = m_stage6f20;
        m_envSlot4aa0 = m_resources4a98->Request(parameter);
    }
    ChangeVfx* vfx = dat_141568368;
    vfx->sub_1409644b0(1, m_session7c.m_kind0c, 0, 1, 1);
    vfx->sub_1409644b0(11, m_session7c.m_kind0c, 0, 1, 1);
    if (sub_1403f7800() && m_session7c.m_kind0c == 42) vfx->sub_1409644b0(0, 5, 0, 1, 1);
    g_14157f980->Load();
    NEXT_JOB(2, JobStageLoad);
}

void MainSystem::JobStageLoad(Job::HandlePrefix* job) {
    if (!SceneCtrl::GetInstancePtr()->IsStageLoaded()) return;
    if (m_resources4a98 != nullptr && !m_resources4a98->IsLoadCompleted()) {
        m_resources4a98->Update();
        return;
    }
    ChangeVfx* vfx = dat_141568368;
    vfx->sub_140964390();
    if (!vfx->sub_140964350()) return;
    if (!g_14157f980->IsLoaded()) return;
    PARTS->sub_140170b70();
    if (dat_1415681b8 != nullptr) dat_1415681b8->sub_14080fd50();
    g_14157fa70->sub_1401736f0();
    g_14157fa70->sub_140173740(m_stage6f20);
    if (m_session7c.Func092800()) g_14157fa70->sub_140172960();
    if (sub_140086cb0() && Func155F70()) g_14157fa70->sub_140172910();
    NEXT_JOB(2, JobStageCreate);
}

void MainSystem::JobStageCreate(Job::HandlePrefix* job) {
    PARTS->sub_140170f90();
    if (!PARTS->sub_140170b10()) return;
    ChangeQuest* quest = dat_1415681b8;
    if (quest != nullptr && !quest->sub_14080f150()) return;
    if (!g_14157fa70->sub_140172760()) return;
    if (STAGE != nullptr) {
        STAGE->sub_14026a9e0(m_world6f00, 0);
        Common::JobManager::GetInstancePtr()->SetCallback(2, m_callback6f10);
        if (!STAGE->sub_140269c50()) return;
        Common::JobManager::GetInstancePtr()->SetCallback(2, nullptr);
        if (quest != nullptr && sub_140816c90()) {
            ChangeQuestData* data = quest->sub_14080dbc0();
            if (data != nullptr) {
                const ChangeQuestStages* list = data->GetDatac4();
                if (list != nullptr) {
                    for (int i = 0; i < sizeof(list->m_stages) / sizeof(list->m_stages[0]); ++i) {
                        for (int j = 0; j < sizeof(list->m_stages) / sizeof(list->m_stages[0]); ++j) {
                            int from = list->m_stages[i];
                            int to = list->m_stages[j];
                            if (from == -1 || to == -1 || from != m_stage6f20) continue;
                            StageGate* gate = GATES->FindGate(from, to);
                            int state = GATES->GetState(from, to);
                            if (gate != nullptr) reinterpret_cast<StageGateMarks*>(m_stage4a68)->SetGate(from, to, state);
                        }
                    }
                }
            }
        }
    }
    PARTS->sub_140170ec0();
    if (quest != nullptr) quest->sub_14080ed10();
    Shot::Manager::GetInstancePtr()->CreateRuntimes(nullptr);
    Common::SceneResourceManager::TextureIds ids;
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (m_resources4a98 != nullptr && scene != nullptr) {
        m_resources4a98->SetUp(scene);
        m_resources4a98->ReleaseFiles();
        m_resources4a98->GetTextureIds(ids, m_envSlot4aa0);
        if (ids.env_toon != -1) scene->SetEnvToonTextureId(ids.env_toon);
    }
    g_14157f980->CreateRuntime();
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] == nullptr) continue;
        m_players3a58[i]->vf34();
        if (m_players3a58[i]->GetBody() != nullptr) {
            MapWorld* map = static_cast<int>(g_141587a58.size()) > 0 ? g_141587a58[0] : nullptr;
            m_players3a58[i]->GetBody()->vf34(map != nullptr ? map->GetPhysics() : nullptr);
        }
        m_players3a58[i]->vf20();
    }
    CameraManager::GetInstancePtr()->SetCamera(m_camera4ac8, CameraFixed(0));
    Hit::GetInstancePtr()->ResetAll();
    Hit::GetInstancePtr()->Init(0, static_cast<HitHavokWorld*>(m_arg6f08));
    AddJobs();
    m_changeTimecbb8 = GetTimeBaseCount() - m_changeTimecbb8;
    Mob* mob = GetLocalMob();
    if (mob != nullptr) mob->SetControl(0);
    MonitorLock lock(m_monitor);
    sub_14016bc90();
    ADD_JOB(2, JobStageSend, nullptr);
    GetJobs()->Remove(job);
}

void MainSystem::JobStageSend(Job::HandlePrefix* job) {
    if (Func155F70()) NET->sub_1401a2a10(m_stage6f20);
    MonitorLock lock(m_monitor);
    if (m_changeJobcbc0 != nullptr) {
        GetJobs()->Remove(m_changeJobcbc0);
        m_changeJobcbc0 = nullptr;
    }
    if (m_changeJobcbc8 != nullptr) {
        GetJobs()->Remove(m_changeJobcbc8);
        m_changeJobcbc8 = nullptr;
    }
    ADD_JOB(2, JobStageSync, nullptr);
    GetJobs()->Remove(job);
}

void MainSystem::JobStageSync(Job::HandlePrefix* job) {
    if (Func155F70()) {
        if (!NET->sub_1401a2680()) return;
        if (STAGE != nullptr) NET->sub_1401a1c70(STAGE->m_id928);
    } else if (STAGE != nullptr) {
        sub_1401a5560(1);
    }
    MonitorLock lock(m_monitor);
    if (m_changeJobcbc0 != nullptr) {
        GetJobs()->Remove(m_changeJobcbc0);
        m_changeJobcbc0 = nullptr;
    }
    if (m_changeJobcbc8 != nullptr) {
        GetJobs()->Remove(m_changeJobcbc8);
        m_changeJobcbc8 = nullptr;
    }
    ADD_JOB(2, JobStageQuest, nullptr);
    GetJobs()->Remove(job);
}

void MainSystem::JobStageQuest(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (quest != nullptr) {
        if (quest->m_map960 == nullptr || !quest->m_map960->sub_1407e3810()) return;
    }
    m_flags24 |= 0x100;
    if (quest != nullptr) {
        if (quest->m_map960 != nullptr) quest->m_map960->sub_1407e4040(m_stage6f20);
        quest->sub_140812670(m_session7c.m_kind0c);
    }
    m_loading6f2c = 0;
    NEXT_JOB(2, JobStageMobs);
}

void MainSystem::JobStageMobs(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (quest->m_map960 != nullptr && quest->m_map960->sub_1407e3760() && IsEveryoneLoaded()) {
        m_flags24 &= ~0x100;
        quest->sub_14080fd80(m_stage6f20);
        NEXT_JOB(2, JobStageFade);
    } else {
        m_flags24 |= 0x100;
    }
}

void MainSystem::JobStageFade(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (!quest->sub_14080f190()) return;
    Common::PortraitManager* portraits = Common::PortraitManager::GetInstancePtr();
    if (portraits != nullptr && !portraits->IsAllPortraitRendered()) return;
    int white = 0;
    if (sub_140817260() && !sub_140819690() && m_changeKind6f30 == 2) white = 1;
    if (m_changeKind6f30 == 4 || white) {
        Common::ScrFade* fade = Common::ScrFade::GetInstancePtr();
        fade->SetDuration(150.0f);
        Common::ScrFade::Color color;
        color.rgba = 0xffffffff;
        fade->SetColor(color);
        fade->StartFadeOut();
    }
    if (quest->m_valueb0) {
        ChangeQuest* current = dat_1415681b8;
        ChangeTalk* talk = current->m_talk920;
        if (talk != nullptr) {
            talk->sub_1408034d0();
            talk->sub_140803350();
        }
        current->sub_140812a90();
    }
    NEXT_JOB(2, JobStageSetUp);
}

void MainSystem::JobStageSetUp(Job::HandlePrefix* job) {
    int white = 0;
    if (sub_140817260() && !sub_140819690() && m_changeKind6f30 == 2) white = 1;
    if ((m_changeKind6f30 == 4 || white) && !Common::ScrFade::GetInstancePtr()->IsFadeOutFinished()) return;
    Common::Message::GetSharedTextDrawManager()->UpdateSettings(8, 1);
    SceneCtrl::GetInstancePtr()->SetupStage();
    NEXT_JOB(2, JobStageEnd);
}

void MainSystem::JobStageEnd(Job::HandlePrefix* job) {
    ChangeQuest* quest = dat_1415681b8;
    if (quest != nullptr) {
        quest->m_area908->PlayEffect(1);
        quest = dat_1415681b8;
        if (quest != nullptr) {
            if (quest->m_map960 != nullptr) quest->m_map960->sub_1407e2900();
            if (sub_140816c90()) quest->sub_14080be40();
        }
    }
    CameraManager::GetInstancePtr()->UpdateClip();
    for (int i = 0; i < 14; ++i) {
        Mob* mob = quest->sub_140813f80(i);
        if (mob != nullptr && !mob->vf65() && mob->vf62()) mob->ResetBody(0);
    }
    m_value6f28 = 0;
    if (quest != nullptr && sub_140816c90()) {
        for (int i = 0; i < 14; ++i) {
            Mob* mob = quest->sub_140813f80(i);
            if (mob == nullptr) continue;
            *reinterpret_cast<int*>(*reinterpret_cast<unsigned char**>(reinterpret_cast<unsigned char*>(mob) + 0x11a8) + 0xd0) = 1;
            if ((*(reinterpret_cast<unsigned char*>(mob) + 0xb0) & 0x10) || reinterpret_cast<ChangeAura*>(mob->GetAura())->m_value0c >= 0) {
                reinterpret_cast<ChangeAura*>(mob->GetAura())->sub_140102810();
            }
        }
    }
    MonitorLock lock(m_monitor);
    if (quest != nullptr) quest->sub_140812590(1, 0);
    GetJobs()->Remove(job);
}

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
