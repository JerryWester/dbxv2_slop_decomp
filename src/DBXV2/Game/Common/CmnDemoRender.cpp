#include "Game/Common/CmnDemoRender.h"

#include "Eva/EmDrawContext.h"
#include "Eva/EmLight.h"
#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/GameRenderPassStateMgr.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Scene.h"
#include "Job/Functor.h"
#include "PostFx/PostFxInterface.h"
#include "XG/Heap.h"

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<PostFx::PostFxInterface>;

namespace PostFx {
extern template void PostFxStateMgrYebis::UpdateState(const PostFxState_Yebis&, unsigned int);
}

namespace Job {
inline Helper::~Helper() { Clear(); }
}

namespace Game {
namespace Common {

// The procedures the scene draws its parts with. RTTI name; GUESS: the rest.
class SubSceneProcedureManager : public Singleton<SubSceneProcedureManager> {
public:
    virtual ~SubSceneProcedureManager();
    CmnDemoRender::Procedure Get(int index) const;               // 0x1402abc10
    void Set(int index, CmnDemoRender::Procedure procedure);  // 0x1402abd00
};
extern SubSceneProcedureManager* g_1415681d8;
extern MapShadowManager* g_141568248;
extern CmnDemoPlayer* g_141582c28;

// Views of the cutscene system and its player.
struct DemoRenderPlayer {
    unsigned char m_pad00[0xa8];
    void* m_stage;  // GUESS
};
struct DemoRenderSystem {
    void* GetStage() const {
        if (m_player == nullptr) {
            return nullptr;
        }
        return m_player->m_stage;
    }

    unsigned char m_pad00[0x18];
    DemoRenderPlayer* m_player;
};
extern DemoRenderSystem* g_1415681e0;

inline bool HasManagers(const PostFx::PostFxStateMgrYebis* states,
                        const PostFx::PostFxColorFilterStateMgrYebis* filters) {
    return states != nullptr && filters != nullptr;
}

CmnDemoRender::CmnDemoRender()
    : m_procedure5(nullptr),
      m_procedure6(nullptr),
      m_procedure0(nullptr),
      m_procedure1(nullptr),
      m_procedure2(nullptr),
      m_procedure10(nullptr),
      m_procedure11(nullptr),
      m_procedure13(nullptr),
      m_shadow(nullptr),
      m_backgroundLight(Eva::EmMathConst::vX),
      m_updateJob(nullptr),
      m_renderJob(nullptr),
      m_postRenderJob(nullptr),
      m_isSaved(0),
      m_isEnabled(0) {
    for (int i = 0; i < 32; ++i) {
        m_unknown20[i] = nullptr;
    }
    for (int i = 0; i < LIGHT_NUM; ++i) {
        m_lights[i] = Eva::EmMathConst::vX;
    }
    SubSceneProcedureManager* procedures = g_1415681d8;
    m_procedure5 = procedures->Get(5);
    m_procedure6 = procedures->Get(6);
    m_procedure0 = procedures->Get(0);
    m_procedure1 = procedures->Get(1);
    m_procedure2 = procedures->Get(2);
    m_procedure10 = procedures->Get(10);
    m_procedure11 = procedures->Get(11);
    m_procedure13 = procedures->Get(13);
    m_shadow = g_141568248->GetCallback();
}

inline CmnDemoRender::~CmnDemoRender() {
    SubSceneProcedureManager* procedures = g_1415681d8;
    procedures->Set(5, m_procedure5);
    procedures->Set(6, m_procedure6);
    procedures->Set(0, m_procedure0);
    procedures->Set(1, m_procedure1);
    procedures->Set(2, m_procedure2);
    procedures->Set(10, m_procedure10);
    procedures->Set(11, m_procedure11);
    procedures->Set(13, m_procedure13);
    MapShadowManager* shadows = g_141568248;
    if (m_shadow != nullptr) {
        shadows->SetCallback(m_shadow);
    } else {
        shadows->ClearCallback();
    }
    GameRenderPass* pass = GameRenderPass::GetInstancePtr();
    pass->Stop();
    pass->FinalizeDecal();
    pass->FinalizePortrait();
    pass->FinalizePostFx();
    pass->FinalizeSSPL();
    pass->FinalizeDynToonLight();
    pass->FinalizeDynToonRenderer();
    pass->ResetGameRenderPassState();
    Clear();
}

void CmnDemoRender::Restore() {
    if (m_isSaved != 0) {
        PostFx::PostFxInterface* postFx = PostFx::PostFxInterface::GetInstancePtr();
        PostFx::PostFxStateMgrYebis* states = postFx->GetYebisPostFxStateMgr();
        PostFx::PostFxColorFilterStateMgrYebis* filters = postFx->GetYebisPostFxColorFilterStateMgr();
        if (HasManagers(states, filters)) {
            states->UpdateState(m_postFx, 0);
            filters->UpdateState(m_filter, 0);
        }
    }
    Scene* scene = Scene::GetInstancePtr();
    if (scene != nullptr) {
        scene->SetBGLightDir(m_backgroundLight.x, m_backgroundLight.y, m_backgroundLight.z);
        for (int i = 0; i < LIGHT_NUM; ++i) {
            scene->SetLightDir(i, m_lights[i].x, m_lights[i].y, m_lights[i].z);
        }
    }
}

void CmnDemoRender::RestorePostFx() {
    if (m_isSaved == 0) {
        return;
    }
    PostFx::PostFxInterface* postFx = PostFx::PostFxInterface::GetInstancePtr();
    PostFx::PostFxStateMgrYebis* states = postFx->GetYebisPostFxStateMgr();
    PostFx::PostFxColorFilterStateMgrYebis* filters = postFx->GetYebisPostFxColorFilterStateMgr();
    if (HasManagers(states, filters)) {
        states->UpdateState(m_postFx, 0);
        filters->UpdateState(m_filter, 0);
    }
}

Job::HandlePrefix* CmnDemoRender::RegisterJob(int section, JobCallback callback, void* owner) {
    return RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(section)), this,
                           callback, owner);
}

template <class Manager, class State>
inline void CopyState(State& out, const Manager* manager, unsigned int screen) {
    if (manager->m_states != nullptr && screen < manager->m_screen_num) {
        out = manager->m_states[screen];
    }
}

void CmnDemoRender::Save() {
    if (g_1415681e0 == nullptr || g_1415681e0->GetStage() == nullptr) {
        return;
    }
    PostFx::PostFxInterface* postFx = PostFx::PostFxInterface::GetInstancePtr();
    PostFx::PostFxStateMgrYebis* states = postFx->GetYebisPostFxStateMgr();
    PostFx::PostFxColorFilterStateMgrYebis* filters = postFx->GetYebisPostFxColorFilterStateMgr();
    if (HasManagers(states, filters)) {
        CopyState(m_postFx, states, 0);
        CopyState(m_filter, filters, 0);
        m_isSaved = 1;
    }
    Scene* scene = Scene::GetInstancePtr();
    if (scene != nullptr) {
        m_backgroundLight = scene->GetBGLight()->m_direction;
        for (int i = 0; i < LIGHT_NUM; ++i) {
            m_lights[i] = scene->GetLightDirection(i);
        }
    }
}

void CmnDemoRender::Start() {
    GameRenderPass* pass = GameRenderPass::GetInstancePtr();
    const float frameRate = GetFrameRateMultiplier();
    pass->ResetGameRenderPassState();
    pass->InitializeDynToonRenderer();
    pass->InitializeDynToonLight();
    pass->InitializeSSPL();
    pass->InitializePostFx(frameRate, 1);
    pass->InitializePortrait();
    pass->InitializeDecal();
    pass->SetFrameRate(GetFrameRateMultiplier());
    GameRenderPassStateMgr* states = pass->GetGRPStateMgr();
    if (states != nullptr) {
        GameRenderPassState state;
        states->GetCurrentState(state);
        state.unk00 = 1;
        state.unk04 = 1;
        state.unk08 = 1;
        state.unk10 = 1;
        state.unk28 = 0;
        states->UpdateState(state);
    }
    pass->Start(0x33b);
    m_isSaved = 0;
    m_updateJob = RegisterJob(2, &CmnDemoRender::WaitForScene, nullptr);
}

void CmnDemoRender::PostRender(Job::HandlePrefix* job) {
    if (g_141582c28 == nullptr || g_141582c28->sub_1402b0fc0() != 0 || g_141582c28->GetState() == 0 ||
        m_isEnabled == 0) {
        return;
    }
    Scene::GetInstancePtr()->PostRenderMain();
}

inline void SetPriority(Eva::EmGeDeviceContext* device, unsigned int subScene) {
    device->SetPrioritySubScene(subScene);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
}

void CmnDemoRender::Render(Job::HandlePrefix* job) {
    if (g_141582c28 == nullptr || g_141582c28->sub_1402b0fc0() != 0 || g_141582c28->GetState() == 0 ||
        m_isEnabled == 0) {
        return;
    }
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmGeDeviceContext* device = draw->GetContext(0)->GetGeDeviceContext();
    device->PushPriority();
    SetPriority(device, 28);
    Scene::GetInstancePtr()->UpdateSystemTime(GetFrameDelta());

    device->PushPriority();
    SetPriority(device, 24);
    Scene::GetInstancePtr()->UpdateCamera();
    Scene::GetInstancePtr()->PreRender();
    device->PopPriority();
    device->ApplyPriority();

    device->PushPriority();
    GameRenderPass* pass = GameRenderPass::GetInstancePtr();
    if (pass->NeedsRestart()) {
        pass->Restart();
    }
    pass->Execute();
    device->PopPriority();
    device->ApplyPriority();

    Scene::GetInstancePtr()->PreRenderMain();
    for (unsigned int i = 0; i < draw->GetContextNum(); ++i) {
        Eva::EmGeDeviceContext* each = draw->GetContext(i)->GetGeDeviceContext();
        each->SetZBufferState(1, 1);
        each->PopPriority();
    }
}

void CmnDemoRender::WaitForScene(Job::HandlePrefix* job) {
    if (!Scene::GetInstancePtr()->IsInitCompleted() || m_isEnabled == 0) {
        return;
    }
    if (m_updateJob != nullptr) {
        Remove(m_updateJob);
        m_updateJob = nullptr;
    }
    m_renderJob = RegisterJob(0x15, &CmnDemoRender::Render, nullptr);
    m_postRenderJob = RegisterJob(0x18, &CmnDemoRender::PostRender, nullptr);
    m_updateJob = RegisterJob(2, &CmnDemoRender::Idle, nullptr);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
