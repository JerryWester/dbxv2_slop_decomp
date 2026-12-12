#include "XG/Heap.h"
#include "Game/Menu/LoadQuest.h"
#include "Game/Common/OggyBaseJob.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "Game/Common/ScrFade.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;

namespace Game { namespace Menu {
// GUESS: names. Views of the global services used here.
class LoadBattleCamera {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void SetView(const Eva::EmVector& position, const Eva::EmVector& target) = 0;  // +0xb0
};
struct LoadCameraManager {
    Eva::EmCamera* GetMainCamera();           // sub_1400b9180
    LoadBattleCamera* GetCamera(int screen);  // sub_1400b9ec0
    void Update(float elapsed);               // sub_1400b9c80
};
struct LoadShadowManager {
    void SetParam(const Common::ShadowParam& param);  // sub_1402d4fa0
    void Update();                                    // sub_1402d5190
};
struct LoadQuestBattle {
    void Start(int value);  // sub_1407ca830
};
struct LoadModeView {
    unsigned char unknown000[0x908];
    LoadQuestBattle* quest;
};
struct LoadSystemView {
    enum { kStarted = 0x200, kQuestReady = 0x400, kLoadEnded = 0x800, kLoaded = 0x1000 };
    unsigned char unknown00[0x24];
    unsigned int flags;
};
struct LoadSoundManager {
    void Func39D0(unsigned int index);  // sub_1409639d0
};
struct LoadJobManager;
Job::QueuePrefix* sub_1402c8c40(LoadJobManager* manager, int section);

extern LoadCameraManager* g_14157f168;
extern LoadShadowManager* g_141568248;
extern LoadModeView* g_1415681b8;
extern LoadSystemView* g_1415681c0;
extern LoadSoundManager* g_141568368;
extern LoadJobManager* g_141568168;
extern Common::ScrFade* g_141568230;

LoadQuest::LoadQuest(int kind) : LoadNormal(kind) {
    m_state = kWaitStart;
    for (int i = 0; i < kJobCount; ++i) {
        m_jobs[i] = nullptr;
    }
}

inline LoadQuest::~LoadQuest() {
    ReleaseJobs();
}

void LoadQuest::vf09(float elapsed) {
    LoadNormal::vf09(elapsed);
    LoadSystemView* system = g_1415681c0;
    switch (m_state) {
    case kWaitStart:
        if (system->flags & LoadSystemView::kStarted) {
            if (!GetKind()) {
                m_jobs[0] = RegisterJob(sub_1402c8c40(g_141568168, 2), this, &LoadQuest::ShadowJob, nullptr);
                m_jobs[1] = RegisterJob(sub_1402c8c40(g_141568168, 14), this, &LoadQuest::CameraJob, nullptr);
                m_jobs[2] = RegisterJob(sub_1402c8c40(g_141568168, 18), this, &LoadQuest::LightingJob, nullptr);
                m_jobs[3] = RegisterJob(sub_1402c8c40(g_141568168, 21), this, &LoadQuest::RenderJob, nullptr);
            }
            m_state = kWaitQuest;
        }
        break;
    case kWaitQuest:
        if (system->flags & LoadSystemView::kLoaded) {
            if (!GetKind()) {
                LoadQuestBattle* quest = g_1415681b8->quest;
                if (quest != nullptr) {
                    quest->Start(0);
                }
            }
            m_state = kWaitSound;
        }
        break;
    case kWaitSound:
        if (system->flags & LoadSystemView::kQuestReady) {
            if (!GetKind()) {
                g_141568368->Func39D0(-1);
            }
            m_state = kWaitEnd;
        }
        break;
    case kWaitEnd:
        system->flags |= LoadSystemView::kLoadEnded;
        if (!GetKind()) {
            ReleaseJobs();
            Common::ScrFade* fade = g_141568230;
            Common::ScrFade::Color color;
            color.rgba = 0xff000000;
            fade->SetColor(color);
            fade->SetDuration(elapsed);
            fade->StartFadeOut();
        }
        m_state = kFinished;
        break;
    }
}

void LoadQuest::ReleaseJobs() {
    for (int i = 0; i < kJobCount; ++i) {
        Job::HandlePrefix* job = m_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_jobs[i] = nullptr;
        }
    }
}

void LoadQuest::RenderJob(Job::HandlePrefix*) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    if (draw == nullptr) {
        return;
    }
    Eva::EmDrawContext* context = draw->GetContext(0);
    if (context == nullptr) {
        return;
    }
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    LoadCameraManager* cameras = g_14157f168;
    Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
    scene->SetMainCamera(cameras->GetMainCamera());
    scene->SetEnvMap(nullptr);
    device->SetPrioritySubScene(28);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    device->PushPriority();
    device->SetPrioritySubScene(24);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    scene->UpdateCamera();
    scene->PreRender();
    device->PopPriority();
    device->ApplyPriority();
    scene->PreRenderMain();
}

void LoadQuest::CameraJob(Job::HandlePrefix*) {
    LoadCameraManager* manager = g_14157f168;
    LoadBattleCamera* camera = manager->GetCamera(0);
    if (camera != nullptr) {
        const Eva::EmVector position(0.0f, 0.0f, -3.0f, 1.0f);
        const Eva::EmVector target(0.0f, 0.0f, 0.0f, 1.0f);
        camera->SetView(position, target);
    }
    manager->Update(Common::GetFrameDelta());
}

void LoadQuest::LightingJob(Job::HandlePrefix*) {
    Singleton<Common::LightingInterface>::GetInstancePtr()->Update();
}

void LoadQuest::ShadowJob(Job::HandlePrefix*) {
    Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
    LoadShadowManager* shadows = g_141568248;
    const Eva::EmCamera* camera = g_14157f168->GetMainCamera();
    Common::ShadowParam param;
    scene->GetShadowParam(param);
    scene->SetMainCamera(camera);
    shadows->SetParam(param);
    shadows->Update();
}

void LoadQuest::vf18() {
    LoadNormal::vf18();
}
}}}  // namespace XG::Game::Menu
