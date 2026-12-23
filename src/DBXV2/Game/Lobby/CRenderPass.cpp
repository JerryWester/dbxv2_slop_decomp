#include "Game/Lobby/ILobbyChara.h"

#include "Game/Lobby/CRenderPass.h"

#include "Eva/EmDrawContext.h"
#include "GE/Device.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/MapShadowManager.h"
#include "Game/Common/SubSceneProcedureManager.h"
#include "Game/Common/System/RenderSettings.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Job/Functor.h"
#include "RenderPass/RenderPass.h"

#include <string.h>

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
extern Common::MapShadowManager* g_141568248;
extern Common::SubSceneProcedureManager* g_1415681d8;

namespace Lobby {
namespace {

inline Common::RenderPassSubSceneId SubScene(int id) { return static_cast<Common::RenderPassSubSceneId>(id); }

inline Job::QueuePrefix* GetDrawSection() {
    return reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17));
}

inline Eva::EmDrawContext* GetContext(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    return draw->GetContext(job->GetContextId());
}

// The priority of the context, one step later than the last draw.
inline Eva::EmCommandPriority GetNextPriority(Eva::EmDrawContext* context) {
    Eva::EmCommandPriority priority = context->GetGeDeviceContext()->GetPriority();
    ++reinterpret_cast<GE::Priority&>(priority).user;
    return priority;
}

// The priority that the job was submitted with.
inline void ApplyPriority(Eva::EmDrawContext* context, Job::HandlePrefix* job) {
    Eva::EmCommandPriority priority;
    priority.value = static_cast<unsigned int>(reinterpret_cast<unsigned __int64>(job->GetTarget()));
    context->GetGeDeviceContext()->SetPriority(priority);
    context->GetGeDeviceContext()->ApplyPriority();
}

// GUESS: name and meaning of the setting.
inline bool IsReflectionEnabled() {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    return desc.unk0c > 0;
}

}  // namespace

inline void CRenderPass::DrawMap(Eva::EmDrawContext* context) {
    CMapAdaptor::GetInstance()->sub_1403b2790(context);
}

inline void CRenderPass::DrawReflectionIfEnabled(Eva::EmDrawContext* context) {
    if (IsReflectionEnabled()) {
        DrawReflection(context);
    }
}

static void DrawNothing(Eva::EmDrawContext*) {}

// The callbacks of the sub scenes.
static void DrawSubScene7(Eva::EmDrawContext* context, void* target) {
    ILobbyChara* chara = static_cast<ILobbyChara*>(target);
    if (chara != nullptr && chara->m_unk5a8 != nullptr) {
        if (chara->m_unk39c && chara->m_unk5a8->vf138()) {
            chara->vf38(context);
        } else {
            chara->vf36(context);
        }
    }
}

static void DrawSubScene2(Eva::EmDrawContext* context, void* target) {
    ILobbyChara* chara = static_cast<ILobbyChara*>(target);
    if (chara != nullptr) {
        chara->vf40(context);
    }
}

static void DrawSubScene1(Eva::EmDrawContext* context, void* target) {
    ILobbyChara* chara = static_cast<ILobbyChara*>(target);
    if (chara != nullptr) {
        chara->vf39(context);
    }
}

static void DrawSubScene20(Eva::EmDrawContext* context, void* target) {
    ILobbyChara* chara = static_cast<ILobbyChara*>(target);
    if (chara != nullptr) {
        chara->vf42(context);
    }
}

static void DrawSubScene22(Eva::EmDrawContext* context, void* target) {
    ILobbyChara* chara = static_cast<ILobbyChara*>(target);
    if (chara != nullptr) {
        chara->vf44(context);
    }
}

static void DrawSubScene21(Eva::EmDrawContext* context, void* target) {
    ILobbyChara* chara = static_cast<ILobbyChara*>(target);
    if (chara != nullptr) {
        chara->vf43(context);
    }
}

// The jobs; their target is the character.
static void Draw7Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* chara = job->GetTarget();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass != nullptr) {
        if (chara != nullptr) {
            pass->CallRenderPassSubSceneProcedure(context, SubScene(7), &DrawSubScene7, chara);
        }
        job->Detach();
    }
}

static void Draw2Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* chara = job->GetTarget();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass != nullptr) {
        if (chara != nullptr) {
            pass->CallRenderPassSubSceneProcedure(context, SubScene(2), &DrawSubScene2, chara);
        }
        job->Detach();
    }
}

static void Draw1Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* chara = job->GetTarget();
    if (chara != nullptr) {
        Common::GameRenderPass::GetInstancePtr()->CallRenderPassSubSceneProcedure(context, SubScene(1),
                                                                                  &DrawSubScene1, chara);
    }
    job->Detach();
}

static void Draw20Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* chara = job->GetTarget();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass != nullptr) {
        if (chara != nullptr) {
            pass->CallRenderPassSubSceneProcedure(context, SubScene(20), &DrawSubScene20, chara);
        }
        job->Detach();
    }
}

static void Draw22Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* chara = job->GetTarget();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass != nullptr) {
        if (chara != nullptr) {
            pass->CallRenderPassSubSceneProcedure(context, SubScene(22), &DrawSubScene22, chara);
        }
        job->Detach();
    }
}

static void Draw21Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    void* chara = job->GetTarget();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass != nullptr) {
        if (chara != nullptr) {
            pass->CallRenderPassSubSceneProcedure(context, SubScene(21), &DrawSubScene21, chara);
        }
        job->Detach();
    }
}

// The jobs of the scene; their target is the priority.
static void DrawMapJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    ApplyPriority(context, job);
    CRenderPass::GetInstance()->DrawMap(context);
    job->Detach();
}

// Not exact: the game calls DrawReflection here, cl expands it.
static void DrawReflectionJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    ApplyPriority(context, job);
    context->SetCommonMaterial(RenderPass::GetTechIndex(static_cast<RenderPass::RenderTechniqueId>(0x2c)));
    CRenderPass::GetInstance()->DrawReflectionIfEnabled(context);
    job->Detach();
}

static void SubmitJob(Job::QueuePrefix* section, Job::Functor<void>::Callback callback, void* target) {
    section->Submit(XG_NEW Job::Functor<void>(callback), target);
}

// The procedures of the sub scenes 6 and 0.
static void SubmitMap(Eva::EmDrawContext* context) {
    const Eva::EmCommandPriority priority = GetNextPriority(context);
    Job::QueuePrefix* section = GetDrawSection();
    SubmitJob(section, &DrawMapJob, reinterpret_cast<void*>(static_cast<unsigned __int64>(priority.value)));
}

static void SubmitReflection(Eva::EmDrawContext* context) {
    const Eva::EmCommandPriority priority = GetNextPriority(context);
    Job::QueuePrefix* section = GetDrawSection();
    SubmitJob(section, &DrawReflectionJob, reinterpret_cast<void*>(static_cast<unsigned __int64>(priority.value)));
}

// Called between begin and end of the shadow of the map.
static void SetupShadowWorld(int) {
    LobbyMapView* map = CMapAdaptor::GetInstance()->sub_1403b2c30();
    if (map != nullptr && g_141568248 != nullptr) {
        g_141568248->SetupWorld(reinterpret_cast<MapWorld*>(map));
    }
}

CRenderPass::CRenderPass() : m_initialized8(0) {
    memset(m_unkc, 0, sizeof(m_unkc));
    m_unk28c = false;
}

void CRenderPass::SubmitDraw7(ILobbyChara* chara) {
    Job::QueuePrefix* section = GetDrawSection();
    if (section != nullptr) {
        SubmitJob(section, &Draw7Job, chara);
    }
}

void CRenderPass::SubmitDrawMain(ILobbyChara* chara) {
    Job::QueuePrefix* section = GetDrawSection();
    if (section != nullptr) {
        SubmitJob(section, &Draw1Job, chara);
        if (chara->m_unk5a8 != nullptr) {
            if (chara->m_unk5a8->vf136(2)) {
                SubmitJob(section, &Draw21Job, chara);
            }
            if (chara->m_unk5a8->vf136(1)) {
                SubmitJob(section, &Draw2Job, chara);
                if (chara->m_unk5a8->vf136(2)) {
                    SubmitJob(section, &Draw22Job, chara);
                }
            }
        }
    }
}

void CRenderPass::SubmitDraw20(ILobbyChara* chara) {
    Job::QueuePrefix* section = GetDrawSection();
    if (section != nullptr) {
        if (chara->m_unk5a8 != nullptr && chara->m_unk5a8->vf136(2)) {
            SubmitJob(section, &Draw20Job, chara);
        }
    }
}

void CRenderPass::Finalize() {
    if (!m_initialized8) {
        return;
    }
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    Common::SubSceneProcedureManager* procedures = g_1415681d8;
    g_141568248->ClearCallback();
    procedures->Clear();
    pass->Stop();
    pass->FinalizePostFx();
    pass->FinalizeSSPL();
    pass->FinalizeDynToonLight();
    pass->FinalizeDynToonRenderer();
    pass->ResetGameRenderPassState();
    m_initialized8 = 0;
}

void CRenderPass::Initialize() {
    Finalize();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    Common::SubSceneProcedureManager* procedures = g_1415681d8;
    Common::MapShadowManager* shadows = g_141568248;
    Common::GameRenderPassStateMgr* states = pass->GetGRPStateMgr();
    pass->ResetGameRenderPassState();
    pass->InitializeDynToonRenderer();
    pass->InitializeDynToonLight();
    pass->InitializeSSPL();
    pass->InitializePostFx(Common::GetFrameRateMultiplier(), 1);
    pass->SetFrameRate(Common::GetFrameRateMultiplier());
    {
        Common::GameRenderPassState state;
        states->GetCurrentState(state);
        state.unk00 = 1;
        state.unk04 = 1;
        state.unk08 = 1;
        state.unk34 = 1;
        state.unk38 = 1;
        state.unk28 = 0;
        states->UpdateState(state);
    }
    pass->Start(0x33b);
    procedures->Set(5, &DrawNothing);
    procedures->Set(7, &DrawNothing);
    procedures->Set(6, &SubmitMap);
    procedures->Set(0, &SubmitReflection);
    procedures->Set(2, &DrawNothing);
    shadows->SetCallback(&SetupShadowWorld);
    m_initialized8 = 1;
    m_unk28c = false;
}

void CRenderPass::DrawReflection(Eva::EmDrawContext* context) {
    if (IsReflectionEnabled()) {
        CMapAdaptor::GetInstance()->sub_1403b2850(context);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
