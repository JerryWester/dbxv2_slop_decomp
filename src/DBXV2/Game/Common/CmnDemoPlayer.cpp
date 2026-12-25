#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/CmnDemoActor.h"
#include "XG/Heap.h"
#undef interface
#include <string.h>
#include "Afx/IFramework.h"
#include "DynToon/DynToonRUController.h"
#include "Eva/EmCamera.h"
#include "Eva/EmDrawContext.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Battle/SceneCtrl.h"
#include "Game/Common/Chara.h"
#include "Game/Common/CharaAnimation.h"
#include "Game/Common/CmnDemoRender.h"
#include "Game/Common/CmnDemoStage.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GrassActionResourceLoader.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/MapShadowManager.h"
#include "Game/Common/Scene.h"
#include "Game/Demo/Actor.h"
#include "Game/Demo/FileName.h"
#include "Game/Demo/Movie.h"
#include "Game/Demo/Player.h"
#include "Game/Menu/LoadNormal.h"
#include "Game/Pe/Manager.h"
#include "Game/Vfx/Manager.h"
#include "Job/Functor.h"
#include "render_pass_x64/XG/SingletonObj.h"

// Retail keeps these out of line. Use the SDK bodies.
extern template void std::vector<XG::SingletonObjBase*>::_Tidy();
extern template void std::vector<XG::SingletonObjBase*>::reserve(size_t);

// Helper cleanup is expanded here, as in the other owners; no native body.
namespace XG { namespace Job { inline Helper::~Helper() { Clear(); } } }

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
namespace Game { namespace Battle { namespace Core {
// The sounds of a battle. Partial view of the class the RTTI names: only the
// size and what the loading calls. GUESS: what the functions do.
class BtlSound : public Singleton<BtlSound> {
public:
    BtlSound();                              // 0x1401724f0
    virtual ~BtlSound();
    void sub_140172870();
    void sub_1401736f0();                    // requests a bank
    void sub_140173740(int stage);    // requests a bank of the stage
private:
    unsigned char m_unknown08[0x58];
};
static_assert(sizeof(BtlSound) == 0x60, "allocation size");
} } }
}

namespace XG { namespace Game { namespace Common {
// Declaration-only view of the existing Demo::MainSystem singleton. The
// account/network names on the two folded getters do not describe this receiver.
struct DemoPlayParam {
    DemoPlayParam(const char* name, float frameRate)
        : m_name00(name), m_unknown20(0), m_file28(nullptr), m_unknown30(0), m_unknown34(-1), m_frameRate38(frameRate) {}
    std::string m_name00;
    int m_unknown20;
    const Demo::FileHeader* m_file28;
    int m_unknown30;
    int m_unknown34;
    float m_frameRate38;
};
struct DemoSystemView {
    Demo::Actor* sub_1402b06a0();
    int sub_140043140();                           // folded; GUESS: whether it was skipped
    void sub_1402a91c0();                          // folded
    void sub_1403792c0(const DemoPlayParam& param);
    void sub_1403794f0(int value);
    int sub_140379550();                           // GUESS: whether it is ready to start
    int sub_140379540();
    int sub_1400431a0();                           // folded 0x1400431a0
    void sub_140379360();
    void sub_140379440();
    void sub_1403795c0();

    unsigned char m_unknown00[0x18];
    Demo::Player* m_player18;
};
// What this file calls of Demo::Player and Demo::Camera.
struct DemoPlayerView {
    int sub_1401fd680();                           // folded; GUESS: whether it is over
};
struct DemoCameraView {
    const Eva::EmCamera* sub_140376380();
};
struct StageName {
    const char* name;
    unsigned char m_unknown08[0x20];
};
extern const StageName g_140fa74b8[];          // the name in each entry of the table of the stages
enum { STAGE_NAME_NUM = 73 };

// The procedures the scene draws its parts with, as in CmnDemoRender.cpp.
class SubSceneProcedureManager : public Singleton<SubSceneProcedureManager> {
public:
    virtual ~SubSceneProcedureManager();
    void Set(int index, CmnDemoRender::Procedure procedure);  // 0x1402abd00
};
extern SubSceneProcedureManager* g_1415681d8;
extern MapShadowManager* g_141568248;
extern CmnDemoPlayer* g_141582c28;
extern DemoSystemView* dat_1415681e0;         // 0x1415681e0; use only

extern CmnDemoStage* dat_14157f588;
extern Vfx::Manager* dat_141568368;
extern Battle::Core::BtlSound* dat_14157fa70;
extern const char* g_14148da68;                // "data/demo/"
extern const char* g_14148da70;                // ".dem"
// GUESS: a getter as in Demo/Player, which builds the same path.
inline const char* GetDemoFolder() { return g_14148da68; }
// C716/C717/C718: these bodies remain unread and outside this claim.
void sub_1402b53f0(CmnDemoStage* stage);
int sub_140290000(const char* code);           // character code to id
int GetCharaIndex(int chara);                  // 0x1404c14e0 (GUESS: name)
int sub_1404c1840(int chara);
void sub_140173910(void* sound_banks);

// The characters of a cutscene, in the records of the file.
struct ActorRecord {
    unsigned char m_unknown00[0x40];
};
inline int GetActorNum(const Demo::FileRecord* section) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const char*>(section) + 0x74);
}
inline const ActorRecord* GetActors(const Demo::FileRecord* section, const Demo::FileHeader* file) {
    return reinterpret_cast<const ActorRecord*>(Demo::GetName78(section, reinterpret_cast<const char*>(file)));
}
inline const char* GetActorName(const ActorRecord* actor, const Demo::FileHeader* file) {
    return Demo::GetName00(reinterpret_cast<const Demo::FileRecord*>(actor), reinterpret_cast<const char*>(file));
}

template <class T>
inline void AddSingleton(SingletonObjList* list) {
    list->push_back(XG_NEW SingletonObj<T>(XG_NEW T));
}

CmnDemoPlayer::CmnDemoPlayer()
    : m_render120(nullptr), m_files128(2), m_loaded550(0), m_state554(0),
      m_flags558(0), m_stage55c(0), m_player560(-1), m_player564(-1),
      m_partner568(-1), m_partner56c(-1), m_partnerId570(-1),
      m_load578(nullptr), m_name580(""), m_job5a0(nullptr),
      m_drawCharasJob5a8(nullptr), m_drawStageLateJob5b0(nullptr), m_drawStageJob5b8(nullptr),
      m_file5c0(nullptr), m_camera5c8(nullptr), m_singletons5d0(nullptr),
      m_grass5d8(nullptr), m_flags5e0(0) {
    for (unsigned int i = 0; i < 32; ++i) m_actors20[i] = nullptr;
}

void CmnDemoPlayer::SetupShadow(int arg) {
    if (CmnDemoStage* stage = dat_14157f588) stage->Func4A20();
}

Job::HandlePrefix* CmnDemoPlayer::RegisterJob(int section, JobCallback callback, void* owner) {
    return RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(section)),
                           this, callback, owner);
}

inline void SetPriority(Eva::EmGeDeviceContext* device, unsigned int subScene) {
    device->SetPrioritySubScene(subScene);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
}

void CmnDemoPlayer::JobDrawCharas(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    if (!m_loaded550 || dat_1415681e0->sub_1400431a0() || !m_render120->IsEnabled() || !IsActorsReady()) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    SetPriority(device, 28);
    for (int i = 0; i < ACTOR_NUM; ++i) {
        if (m_actors20[i]) m_actors20[i]->GetChara()->vf09(context);
    }
    device->PopPriority();
}

void CmnDemoPlayer::JobDrawStage(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    CmnDemoStage* stage = dat_14157f588;
    if (!m_loaded550 || dat_1415681e0->sub_1400431a0() || !m_render120->IsEnabled() || !IsActorsReady()) return;
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    SetPriority(device, 30);
    LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    if (stage) stage->Func4B30(context, job);
    device->PopPriority();
}

void CmnDemoPlayer::sub_1402b0440() {
    dat_1415681e0->sub_140379360();
    dat_1415681e0->sub_140379440();
    Clear();
    Battle::ReleaseCharacterFiles(&m_files128);
    m_resources148.Clear();
    for (unsigned int i = 0; i < 32; ++i) {
        if (m_actors20[i]) m_actors20[i]->sub_1402b3170();
        if (m_actors20[i]) {
            delete m_actors20[i];
            m_actors20[i] = nullptr;
        }
    }
    if (dat_14157f588) dat_14157f588->Release();
    if (m_grass5d8) {
        delete m_grass5d8;
        m_grass5d8 = nullptr;
    }
    Scene::GetInstancePtr()->Finalize();
    if (m_flags5e0 & 2) Pe::Manager::GetInstancePtr()->Release();
    if (m_flags5e0 & 4) Battle::SceneCtrl::GetInstancePtr()->Finalize();
    if (m_flags5e0 & 8) dat_141568368->Release();
    if (m_flags5e0 & 16) Battle::CameraManager::GetInstancePtr()->Release();
    if (m_flags5e0 & 32) sub_140173910(dat_14157fa70);
    if (m_singletons5d0) {
        delete m_singletons5d0;
        m_singletons5d0 = nullptr;
    }
    if (m_camera5c8) {
        m_camera5c8->Uninstantiate();
        m_camera5c8 = nullptr;
    }
    if (m_load578) m_load578->vf12();
    if (m_load578) {
        delete m_load578;
        m_load578 = nullptr;
    }
    if (m_render120) {
        delete m_render120;
        m_render120 = nullptr;
    }
    m_loaded550 = 0;
    m_state554 = 0;
    m_flags5e0 = 0;
}

// Emitted here; other files call it too.
Demo::Actor* DemoSystemView::sub_1402b06a0() {
    if (m_player18 != nullptr) return m_player18->m_actor;
    return nullptr;
}

void CmnDemoPlayer::sub_1402b06c0(const char* name, int stage, int flags) {
    if (m_loaded550) return;
    m_flags558 = flags;
    m_render120 = XG_NEW CmnDemoRender;
    m_render120->Start();
    m_singletons5d0 = XG_NEW SingletonObjList(32);
    m_state554 = 0;
    if (Scene::GetInstancePtr()->IsInitCompleted()) Scene::GetInstancePtr()->Finalize();
    Scene::GetInstancePtr()->Initialize();

    {
        SceneResourceManager::LoadParameter parameter;
        parameter.type = SceneResourceManager::TYPE_LIGHTING;
        m_resources148.Request(parameter);
        parameter.type = SceneResourceManager::TYPE_OFF_ENV_TOON;
        m_resources148.Request(parameter);
        parameter.type = SceneResourceManager::TYPE_ENV_TOON;
        parameter.index = stage;
        m_resources148.Request(parameter);
        parameter.type = SceneResourceManager::TYPE_NOISE;
        parameter.index = -1;
        m_resources148.Request(parameter);
        if (m_grass5d8 == nullptr) m_grass5d8 = XG_NEW GrassActionResourceLoader;
    }

    if (Pe::Manager::GetInstancePtr() == nullptr) {
        AddSingleton<Pe::Manager>(m_singletons5d0);
        JobManager* jobs = JobManager::GetInstancePtr();
        Pe::Manager* effects = Pe::Manager::GetInstancePtr();
        Job::QueuePrefix* draw = reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(23));
        Job::QueuePrefix* late = reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(16));
        effects->RegisterJobs(reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(15)), late, draw);
        Pe::Manager::GetInstancePtr()->Load();
        m_flags5e0 |= OWNED_SCREEN_EFFECTS;
    }
    if (dat_141568368 == nullptr) {
        AddSingleton<Vfx::Manager>(m_singletons5d0);
        Vfx::Manager* effects = dat_141568368;
        effects->Init();
        JobManager* jobs = JobManager::GetInstancePtr();
        void* draw = jobs->GetSection(23);
        Job::QueuePrefix* late = reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(16));
        effects->SetQueues(reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(15)), late, draw);
        m_flags5e0 |= OWNED_EFFECTS;
    }
    if (Battle::SceneCtrl::GetInstancePtr() == nullptr) {
        AddSingleton<Battle::SceneCtrl>(m_singletons5d0);
    }
    if (dat_14157fa70 == nullptr) {
        AddSingleton<Battle::Core::BtlSound>(m_singletons5d0);
        dat_14157fa70->sub_1401736f0();
        dat_14157fa70->sub_140172870();
        m_flags5e0 |= OWNED_SOUND;
    }

    m_camera5c8 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, nullptr);
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    const Eva::EmVector position(-5.0f, 2.0f, -5.0f, 1.0f);
    const Eva::EmVector interest(0.0f, 1.0f, 0.0f, 1.0f);
    m_camera5c8->SetPosition(position);
    m_camera5c8->SetInterest(interest);
    m_camera5c8->SetUpVector(-Eva::EmMathConst::vY);
    m_camera5c8->SetFovY(0.785398185f);
    m_camera5c8->SetRoll(0.0f);
    const float width = static_cast<float>(framework->GetClientWidth());
    m_camera5c8->SetAspect(width / static_cast<float>(framework->GetClientHeight()));
    m_camera5c8->SetNearClip(0.5f);
    m_camera5c8->SetFarClip(1000.0f);
    Scene::GetInstancePtr()->SetMainCamera(m_camera5c8);

    m_name580 = name;
    m_stage55c = stage;
    dat_1415681e0->sub_1403794f0(1);
    std::string path(GetDemoFolder());
    path += m_name580.c_str();
    path += g_14148da70;
    Battle::SetCharacterFile(&m_files128, 1, path.c_str(), 1, 0x80);
    Battle::RequestCharacterFiles(&m_files128);
    m_player560 = -1;
    m_player564 = -1;
    m_partner568 = -1;
    m_partner56c = -1;
    m_partnerId570 = -1;
    if (m_load578 == nullptr && (m_flags558 & (LOAD_SCREEN_1 | LOAD_SCREEN_2))) {
        if (m_flags558 & LOAD_SCREEN_1) {
            m_load578 = XG_NEW Menu::LoadNormal(1);
        } else if (m_flags558 & LOAD_SCREEN_2) {
            m_load578 = XG_NEW Menu::LoadNormal(2);
        }
    }
    m_job5a0 = RegisterJob(2, &CmnDemoPlayer::JobLoadStage, nullptr);
    m_drawCharasJob5a8 = RegisterJob(23, &CmnDemoPlayer::JobDrawCharas, nullptr);
    m_drawStageLateJob5b0 = RegisterJob(19, &CmnDemoPlayer::JobDrawStageLate, nullptr);
    m_drawStageJob5b8 = RegisterJob(23, &CmnDemoPlayer::JobDrawStage, nullptr);
}

void CmnDemoPlayer::sub_1402b0fd0() {
    if (m_loaded550) {
        DemoSystemView* system = dat_1415681e0;
        if (!system->sub_1400431a0()) {
            sub_1402b53f0(dat_14157f588);
            m_state554 = 0;
            system->sub_1403795c0();
            m_job5a0 = RegisterJob(2, &CmnDemoPlayer::sub_1402b2a00, nullptr);
        }
    }
}

int CmnDemoPlayer::sub_1402b0fb0() { return dat_1415681e0->sub_140379540(); }
int CmnDemoPlayer::sub_1402b0fc0() { return dat_1415681e0->sub_1400431a0(); }

// C721: the helper body stays external; the factory forwards int/float.
void CmnDemoPlayer::sub_1402b1060(unsigned int slot, int entry, float value) {
    if (m_actors20[slot]) {
        delete m_actors20[slot];
        m_actors20[slot] = nullptr;
    }
    m_actors20[slot] = XG_NEW CmnDemoActor(static_cast<int>(slot));
    m_actors20[slot]->sub_1402b2f10(entry, value);
}

void CmnDemoPlayer::JobDrawStageLate(Job::HandlePrefix* job) {
    if (!m_loaded550 || dat_1415681e0->sub_1400431a0() || !m_render120->IsEnabled() || !IsActorsReady()) return;
    if (CmnDemoStage* stage = dat_14157f588) stage->Func53D0(job);
}

void CmnDemoPlayer::sub_1402b1180() {
    if (m_loaded550) {
        DemoSystemView* system = dat_1415681e0;
        system->sub_140379360();
        system->sub_140379440();
        m_state554 = 0;
        Clear();
    }
}

void CmnDemoPlayer::DrawSubScene13(Eva::EmDrawContext* context) {
    CmnDemoStage* stage = dat_14157f588;
    LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    if (stage) {
        Scene::GetInstancePtr()->SetEnvMap(static_cast<Eva::EmTextureContainer*>(stage->GetUnknown4CF0()));
    } else {
        Scene::GetInstancePtr()->SetEnvMap(nullptr);
    }
    Scene::GetInstancePtr()->PreRenderMain();
}

void CmnDemoPlayer::DrawSubScene1(Eva::EmDrawContext* context) {
    CmnDemoStage* stage = dat_14157f588;
    const int pass = context->GetGDC()->GetPriorityPass();
    if (pass == 1) {
        if (stage) stage->Func4BB0(context);
    } else if (pass == 3) {
        if (stage) stage->Func4B90(context);
    }
}

void CmnDemoPlayer::DrawSubScene2(Eva::EmDrawContext* context) {
    if (static_cast<int>(context->GetGDC()->GetPriorityPass()) == 4) g_141582c28->DrawCharas(context);
}

void CmnDemoPlayer::DrawSubScene7(Eva::EmDrawContext* context) {
    CmnDemoPlayer* player = g_141582c28;
    for (int i = 0; i < ACTOR_NUM; ++i) {
        if (player->m_actors20[i]) player->m_actors20[i]->GetChara()->vf14(context);
    }
}

void CmnDemoPlayer::DrawSubScene5(Eva::EmDrawContext* context) {
    Scene* scene = Scene::GetInstancePtr();
    CmnDemoPlayer* player = g_141582c28;
    for (unsigned int i = 0; i < ACTOR_NUM; ++i) {
        if (player->m_actors20[i]) {
            if (scene) scene->ApplyCharaEdgeParam(context, i, i, i);
            player->m_actors20[i]->GetChara()->vf13(context);
        }
    }
}

void CmnDemoPlayer::DrawSubScene6(Eva::EmDrawContext* context) {
    if (CmnDemoStage* stage = dat_14157f588) stage->Func4B50(context);
}

void CmnDemoPlayer::DrawSubScene0(Eva::EmDrawContext* context) {
    CmnDemoStage* stage = dat_14157f588;
    CmnDemoPlayer* player = g_141582c28;
    for (int i = 0; i < ACTOR_NUM; ++i) {
        if (player->m_actors20[i]) player->m_actors20[i]->GetChara()->vf11(context);
    }
    if (stage) stage->Func4B90(context);
}

void CmnDemoPlayer::DrawSubScene10(Eva::EmDrawContext* context) {
    if (CmnDemoStage* stage = dat_14157f588) stage->Func4B70(context);
}

void CmnDemoPlayer::DrawSubScene8(Eva::EmDrawContext* context) {
    CmnDemoPlayer* player = g_141582c28;
    for (int i = 0; i < ACTOR_NUM; ++i) {
        if (player->m_actors20[i]) player->m_actors20[i]->GetChara()->vf15(context);
    }
}

void CmnDemoPlayer::DrawSubScene11(Eva::EmDrawContext* context) {
    if (CmnDemoStage* stage = dat_14157f588) stage->Func4BD0(context);
}

void CmnDemoPlayer::sub_1402b1540(float elapsed) {
    if (dat_14157f588 && dat_14157f588->sub_1402b53c0() && (m_flags558 & LOAD_CAMERA)) {
        dat_14157f588->sub_14001f580();
    }
}

void CmnDemoPlayer::JobUpdateAfter(Job::HandlePrefix* job) {
    if (!(m_flags558 & LOAD_CAMERA)) return;
    UpdateLoadScreen();
    Scene* scene = Scene::GetInstancePtr();
    Pe::Manager* effects = Pe::Manager::GetInstancePtr();
    MapShadowManager* shadows = g_141568248;
    scene->SetMainCamera(m_camera5c8);
    ShadowParam shadow;
    scene->GetShadowParam(shadow);
    shadows->Update(shadow);
    shadows->UpdateLight();
    effects->sub_14079c5f0();
    for (int i = 0; i < ACTOR_NUM; ++i) {
        if (m_actors20[i]) m_actors20[i]->Update(GetFrameDelta());
    }
}

// Waits for the files, then loads the stage of the cutscene.
void CmnDemoPlayer::JobLoadStage(Job::HandlePrefix* job) {
    UpdateLoadScreen();
    Scene* scene = Scene::GetInstancePtr();
    Pe::Manager* effects = Pe::Manager::GetInstancePtr();
    m_resources148.Update();
    if (m_resources148.IsLoadCompleted()) {
        m_resources148.SetUp(scene);
        m_resources148.ReleaseFiles();
    }
    if (!scene->IsInitCompleted() || !effects->IsLoaded() || !Battle::AreCharacterFilesReady(&m_files128)) return;
    if (m_grass5d8) m_grass5d8->Load();
    m_file5c0 = static_cast<Demo::FileHeader*>(const_cast<void*>(Battle::GetLoadedCharacterFile(&m_files128, 1)));
    Demo::FileHeader::Check(m_file5c0);
    if (m_flags558 & LOAD_EFFECTS) dat_141568368->Request(0, 0, 0, 1, 1);
    if (dat_14157f588 == nullptr) {
        AddSingleton<CmnDemoStage>(m_singletons5d0);
        const Demo::FileRecord* section = static_cast<const Demo::FileRecord*>(m_file5c0->GetSection30());
        if (!HasOwnScene()) {
            if (section) {
                const char* name = Demo::GetName08(section, reinterpret_cast<const char*>(m_file5c0));
                if (name) {
                    const std::string stage(name);
                    std::string each;
                    for (int i = 0; i < STAGE_NAME_NUM; ++i) {
                        each = g_140fa74b8[i].name;
                        if (stage == each) {
                            m_stage55c = i;
                            break;
                        }
                    }
                }
            }
            if (!Battle::SceneCtrl::GetInstancePtr()->m_initialized08) {
                Battle::SceneCtrl::GetInstancePtr()->Initialize();
                const int stage = m_stage55c;
                Battle::SceneCtrl::GetInstancePtr()->RequestStage(&stage);
                m_flags5e0 |= OWNED_SCENE_CTRL;
            }
            dat_14157f588->Load(m_stage55c);
            dat_14157fa70->sub_140173740(m_stage55c);
        }
    }
    Remove(job);
    m_job5a0 = RegisterJob(2, &CmnDemoPlayer::JobLoadCharas, nullptr);
}

// Waits for the stage, then loads the characters and their effects.
void CmnDemoPlayer::JobLoadCharas(Job::HandlePrefix* job) {
    enum { CHARA_CREATED = 100, CHARA_CREATED_LAST = 110 };
    UpdateLoadScreen();
    Vfx::Manager* vfx = dat_141568368;
    if (!HasOwnScene() && !dat_14157f588->sub_1402b53c0()) return;
    vfx->Update();
    if ((m_flags558 & LOAD_EFFECTS) && !vfx->IsReady(0, 0, 0)) return;
    if (Battle::CameraManager::GetInstancePtr() == nullptr) {
        AddSingleton<Battle::CameraManager>(m_singletons5d0);
        Battle::CameraManager::InitParam param;
        param.m_camera00 = 0;
        param.m_flags04 = 1;
        param.m_mob08 = nullptr;
        param.m_flip10 = 0;
        Battle::CameraManager::GetInstancePtr()->Init(&param);
        if (HasOwnScene()) Battle::CameraManager::GetInstancePtr()->SetView(m_camera5c8);
        m_flags5e0 |= OWNED_CAMERA;
    }
    const Demo::FileRecord* section = static_cast<const Demo::FileRecord*>(m_file5c0->GetSection30());
    if (section && !HasOwnScene()) {
        for (int i = 0; i < GetActorNum(section); ++i) {
            const char* code = GetActorName(&GetActors(section, m_file5c0)[i], m_file5c0);
            int chara;
            int entry;
            if (strncmp(code, "XEG", 3) == 0) {
                chara = CHARA_CREATED;
                entry = 121;
            } else {
                chara = sub_140290000(code);
                entry = 120;
            }
            if (m_player560 < 0) {
                if (chara >= CHARA_CREATED && chara <= CHARA_CREATED_LAST) {
                    entry = strncmp(static_cast<const char*>(m_file5c0->GetSection20()), "D99_00", 6) == 0 ? 120 : 0;
                    sub_1402b1060(i, entry, 0.0f);
                    m_player560 = i;
                }
            } else if (m_player564 < 0) {
                if (chara >= CHARA_CREATED && chara <= CHARA_CREATED_LAST) {
                    sub_1402b1060(i, entry, 0.0f);
                    m_player564 = i;
                }
            }
            if (m_partnerId570 >= 0 && sub_1404c1840(m_partnerId570)) {
                // 0x11 and 0x2d stand for each other here: the actor of the
                // other one is made as well.
                int other = 0;
                int id = m_partnerId570;
                int found = 0;
                if (GetCharaIndex(chara) == id) found = 1;
                if (id == 0x11 && GetCharaIndex(chara) == 0x2d) {
                    id = 0x2d;
                    found = 1;
                    other = 1;
                }
                if (m_partnerId570 == 0x2d && GetCharaIndex(chara) == 0x11) {
                    id = 0x11;
                    found = 1;
                    other = 1;
                }
                if (found) {
                    const unsigned int slot = i;
                    if (m_actors20[slot]) {
                        delete m_actors20[slot];
                        m_actors20[slot] = nullptr;
                    }
                    m_actors20[slot] = XG_NEW CmnDemoActor(slot);
                    m_actors20[slot]->sub_1402b3070(slot, id, 0.0f);
                    if (!other) {
                        m_partner568 = i;
                    } else {
                        m_partner56c = i;
                    }
                }
            }
            if (chara >= 0) vfx->Request(2, chara, 0, 1, 1);
        }
    }
    if (!HasOwnScene()) {
        for (int i = 0; i < ACTOR_NUM; ++i) {
            if (m_actors20[i]) {
                m_actors20[i]->sub_1401c0c00(m_file5c0);
                m_actors20[i]->SetUnknown64();
            }
        }
    }
    if (m_grass5d8 && !m_grass5d8->IsLoaded()) return;
    Pe::Manager* effects = Pe::Manager::GetInstancePtr();
    Scene::GetInstancePtr()->Start();
    effects->CreateRuntime();
    Remove(job);
    m_job5a0 = RegisterJob(2, &CmnDemoPlayer::JobSetup, nullptr);
}

// Waits for the characters, then hands everything to the cutscene system.
void CmnDemoPlayer::JobSetup(Job::HandlePrefix* job) {
    UpdateLoadScreen();
    Vfx::Manager* vfx = dat_141568368;
    vfx->Update();
    if (!HasOwnScene()) {
        for (unsigned int i = 0; i < ACTOR_NUM; ++i) {
            if (m_actors20[i] && !m_actors20[i]->IsLoaded()) return;
        }
        if (!vfx->IsReady(2, 0, 0)) return;
    }
    if (dat_14157f588->sub_1402b53c0()) {
        dat_14157f588->SetupCamera(m_camera5c8);
        Scene::GetInstancePtr()->SetMainCamera(m_camera5c8);
    }
    DemoSystemView* system = dat_1415681e0;
    DemoPlayParam param(m_name580.c_str(), GetRenderFrameRate());
    param.m_file28 = m_file5c0;
    system->sub_1403792c0(param);
    for (unsigned int i = 0; i < ACTOR_NUM; ++i) {
        if (m_actors20[i] &&
            (m_player560 == i || m_player564 == i || m_partner568 == i || m_partner56c == i)) {
            IChara* chara = m_actors20[i]->GetChara();
            system->sub_1402b06a0()->sub_1403722c0(i, chara);
        }
    }
    if (m_grass5d8) {
        m_grass5d8->SetResource(Scene::GetInstancePtr());
        m_grass5d8->Release();
    }
    system->sub_1402a91c0();
    Remove(job);
    m_job5a0 = RegisterJob(2, &CmnDemoPlayer::JobWaitMovie, nullptr);
}

// Loaded once the cutscene can start; its movie goes on loading here.
void CmnDemoPlayer::JobWaitMovie(Job::HandlePrefix* job) {
    UpdateLoadScreen();
    DemoSystemView* system = dat_1415681e0;
    Demo::CutMovie* movie = system->m_player18 ? system->m_player18->GetMovie() : nullptr;
    if (movie) movie->Update(GetFrameDelta());
    if (system->sub_140379550()) {
        if (m_flags558 & LOAD_CAMERA) m_render120->sub_1402b4710();
        m_loaded550 = 1;
        Remove(job);
    }
}

void CmnDemoPlayer::DrawCharas(Eva::EmDrawContext* context) {
    for (int i = 0; i < ACTOR_NUM; ++i) {
        if (m_actors20[i]) m_actors20[i]->GetChara()->vf11(context);
    }
}

int CmnDemoPlayer::IsActorsReady() {
    for (unsigned int i = 0; i < ACTOR_NUM; ++i) {
        if (m_actors20[i] && !m_actors20[i]->IsLoaded()) return 0;
    }
    return 1;
}

void CmnDemoPlayer::CopyPose(IChara* from, IChara* to) {
    Eva::EmMatrix world;
    from->vf62(world);
    to->vf139(world);
    to->vf39(from->vf168(0)->GetMainCluster());
    to->vf41(from->vf168(0)->GetBlendCluster());
    to->vf42(from->vf168(0)->GetBlendRatio());
    to->vf01(GetFrameDelta(), 0);
}

void CmnDemoPlayer::DeleteLoadScreen() {
    if (m_load578) m_load578->vf12();
    if (m_load578) {
        delete m_load578;
        m_load578 = nullptr;
    }
}

// The cutscene is over: the characters of this player take the pose of those
// in the cutscene, and the scene is drawn by the callbacks above.
void CmnDemoPlayer::TakeOverDrawing() {
    Scene* scene = Scene::GetInstancePtr();
    DemoSystemView* system = dat_1415681e0;
    for (unsigned int i = 0; i < ACTOR_NUM; ++i) {
        if (m_actors20[i] == nullptr) continue;
        system->sub_1402b06a0()->FinishMorphs();
        if (m_player560 == i) {
            m_actors20[i]->GetChara()->vf21(5, 0, 0.0f, 0);
            IChara* chara = m_actors20[i]->GetChara();
            CopyPose(system->sub_1402b06a0()->sub_140370680(i), chara);
        } else if (system->sub_140043140()) {
            IChara* chara = system->sub_1402b06a0()->sub_140370680(i);
            if (chara) {
                const short motion = chara->vf162();
                CharaAnimation* animation = chara->vf104(-1);
                if (animation) {
                    m_actors20[i]->PlayMotion(motion, animation->m_play.id, animation->m_frame78);
                    CopyPose(chara, m_actors20[i]->GetChara());
                }
            }
        }
    }
    m_render120->Save();
    system->sub_140379360();
    system->sub_140379440();
    SubSceneProcedureManager* procedures = g_1415681d8;
    procedures->Set(5, DrawSubScene5);
    procedures->Set(7, DrawSubScene7);
    procedures->Set(6, DrawSubScene6);
    procedures->Set(8, DrawSubScene8);
    procedures->Set(0, DrawSubScene0);
    procedures->Set(1, DrawSubScene1);
    procedures->Set(2, DrawSubScene2);
    procedures->Set(10, DrawSubScene10);
    procedures->Set(11, DrawSubScene11);
    procedures->Set(13, DrawSubScene13);
    g_141568248->SetCallback(SetupShadow);
    m_render120->Restore();
    m_render120->RestorePostFx();
    scene->SetMainCamera(m_camera5c8);
    {
        MapShadowManager* shadows = g_141568248;
        ShadowParam shadow;
        scene->GetShadowParam(shadow);
        shadows->Update(shadow);
        shadows->UpdateLight();
    }
    if (m_flags558 & LOAD_EFFECTS) {
        MobVfxParam param;
        param.m_effectId00 = 0x230;
        dat_141568368->Play(&param, 0, 0, 0, -1, -1);
    }
}

int CmnDemoPlayer::HasOwnScene() {
    if (m_file5c0 == nullptr) return 0;
    const Demo::FileRecord* section = static_cast<const Demo::FileRecord*>(m_file5c0->GetSection30());
    if (section == nullptr) return 0;
    if (Demo::GetName08(section, reinterpret_cast<const char*>(m_file5c0))) return 0;
    if (GetActors(section, m_file5c0)) {
        int hasChara = 0;
        const ActorRecord* actors = GetActors(section, m_file5c0);
        const Demo::FileRecord* counts = static_cast<const Demo::FileRecord*>(m_file5c0->GetSection30());
        for (int i = 0; i < GetActorNum(counts); ++i) {
            if (sub_140290000(GetActorName(&actors[i], m_file5c0)) != -1) hasChara = 1;
        }
        if (hasChara) return 0;
    }
    if (Demo::GetName40(section, reinterpret_cast<const char*>(m_file5c0)) == nullptr) return 0;
    return 1;
}

void CmnDemoPlayer::UpdateLoadScreen() {
    if (dat_1415681e0->sub_1400431a0()) return;
    if (m_load578) {
        m_load578->vf09(GetFrameDelta());
        m_load578->SubmitDraw(JobManager::GetInstancePtr()->GetSection(23));
    }
}

void CmnDemoPlayer::sub_1402b2a00(Job::HandlePrefix* job) {
    UpdateLoadScreen();
    Battle::CameraManager::GetInstancePtr()->Update(GetFrameDelta());
    if (DemoSystemView* system = dat_1415681e0) {
        if (system->m_player18) {
            if (!reinterpret_cast<DemoPlayerView*>(system->m_player18)->sub_1401fd680()) {
                DeleteLoadScreen();
                return;
            }
        } else if (!system->sub_140379540()) {
            return;
        }
    }
    Remove(job);
    dat_14157f588->HideGates();
    if (!(m_flags558 & LOAD_CAMERA)) return;
    m_state554 = 1;
    Demo::Player* player = dat_1415681e0->m_player18;
    DemoCameraView* view = reinterpret_cast<DemoCameraView*>(player ? player->GetCamera() : nullptr);
    if (view) {
        const Eva::EmCamera* camera = view->sub_140376380();
        if (camera && m_camera5c8) {
            m_camera5c8->SetAspect(camera->GetAspect());
            m_camera5c8->SetFarClip(camera->GetFarClip());
            m_camera5c8->SetNearClip(camera->GetNearClip());
            m_camera5c8->SetFovY(camera->GetFovY());
            m_camera5c8->SetInterest(camera->GetInterest());
            m_camera5c8->SetPosition(camera->GetPosition());
            m_camera5c8->SetUpVector(camera->GetUpVector());
            m_camera5c8->SetRoll(camera->GetRoll());
        }
    }
    TakeOverDrawing();
    m_job5a0 = RegisterJob(7, &CmnDemoPlayer::JobUpdateAfter, nullptr);
}

} } }
