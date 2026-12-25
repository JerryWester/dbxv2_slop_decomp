#include "Game/Event/Archive.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Menu/TitleCmn.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace Procedure {

// Runs the current state; the first update of a state starts at step 0.
template <class T>
void Single<T>::vf01() {
    if (m_state_set40 != 0) {
        SetStep(0);
        m_state_set40 = 0;
    }
    if (m_state28 != nullptr) (static_cast<T*>(this)->*m_state28)();
}

}  // namespace Procedure
}  // namespace Common

namespace Event {

// GUESS: name. View of the menu service that owns the title bar.
struct MenuService {
    Menu::TitleCmn* GetTitle();  // 0x140668cc0
};
extern MenuService* g_1415681d0;

static const float kFadeTime = 20.0f;
static const float kBgmStopTime = 20000.0f;

IPhase* Archive::Create(int mode) {
    return XG_NEW Archive();
}

void Archive::Finish() {
    m_sound.Release();
    m_menu.Release();
    m_scenario.Release();
    m_back.Release();
    m_fade.Restore();
    m_demo.Release();
    SetState(nullptr);
    m_finished = 1;
}

int Archive::GetNextPhase() {
    return m_next_phase < 0 ? 12 : m_next_phase;
}

void Archive::DrawJob(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(0x2b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(0);
    device->ApplyPriority();
    if (!m_demo.IsActive()) {
        if (m_back.IsCreated()) m_back.Draw(context);
        if (m_scenario.IsLoaded() && !m_scenario.IsClosed()) {
            Menu::OggyBase& ui = m_scenario;
            ui.vf11(context);
        }
        if (m_menu.IsLoaded() && !m_menu.IsFinished()) m_menu.Draw(context);
    }
    device->SetCullMode(static_cast<Eva::EmCullMode>(2));
    device->PopPriority();
    Job::HandlePrefix* handle = job;
    handle->Detach();
    m_jobs.remove(handle);
}

// The list of the scenarios is open.
void Archive::StateSelect() {
    if (GetPrevCount() == 0) {
        if (m_title_shown != 0) {
            g_1415681d0->GetTitle()->SetTitle(0x83);
        } else {
            g_1415681d0->GetTitle()->SetValueAndTitle(0x3b, 0x83);
            m_title_shown = 1;
        }
    }
    if (m_scenario.IsClosed()) {
        SetState(&Archive::StateLeave);
    } else if (m_scenario.GetDecision() != Menu::OnlineScenario::DECISION_NONE) {
        if (m_scenario.GetDecision() == Menu::OnlineScenario::DECISION_START) {
            m_selected = m_scenario.GetSelected();
            SetState(&Archive::StateStartQuest);
        } else {
            SetState(&Archive::StateDemoMenu);
        }
    }
}

// Back from a demo.
void Archive::StateReturn() {
    if (GetPrevCount() == 0) {
        m_sound.PlayBgm(0);
        m_sound.PlaySe(0);
    }
    if (m_demo.IsReturned()) {
        m_demo.Finish();
        m_scenario.Open(-1);
        SetState(&Archive::StateSelect);
    }
}

void Archive::StateStartDemo() {
    if (GetPrevCount() == 0) SetStep(0);
    if (GetStep() == 0) {
        if (m_scenario.IsClosed()) {
            if (!m_demo.Start(m_menu.GetDemo(), kFadeTime, kFadeTime)) {
                SetState(&Archive::StateRestart);
                return;
            }
            g_1415681d0->GetTitle()->SetTitleEnd();
            m_title_shown = 0;
            m_sound.StopBgm(static_cast<int>(kBgmStopTime / Common::GetRenderFrameRate()));
            SetStep(1);
        }
    } else if (GetStep() == 1) {
        if (m_demo.IsFadedOut()) {
            m_demo.Prepare();
            m_demo.SetSetting(m_menu.GetDemoSetting());
            SetStep(2);
        }
    } else if (GetStep() == 2) {
        if (m_demo.IsPrepared()) {
            m_demo.Play();
            SetStep(3);
        }
    } else if (GetStep() == 3) {
        if (m_demo.IsActive()) SetState(&Archive::StatePlay);
    }
}

// The demo could not be started: back to the list after a moment.
void Archive::StateRestart() {
    if (GetPrevCount() == 0) m_sound.PlaySe(0);
    if (static_cast<unsigned int>(GetPrevCount()) >= 20) {
        m_scenario.Open(-1);
        SetState(&Archive::StateSelect);
    }
}

void Archive::StateDemoMenu() {
    if (GetPrevCount() == 0) m_menu.Open();
    if (m_menu.IsFinished()) {
        if (m_menu.IsDecided()) {
            m_scenario.Func630420();
            SetState(&Archive::StateStartDemo);
        } else {
            m_scenario.Func630440();
            SetState(&Archive::StateSelect);
        }
    }
}

void Archive::StatePlay() {
    m_demo.Update();
    if (!m_demo.IsActive()) SetState(&Archive::StateReturn);
}

void Archive::StateFadeIn() {
    if (GetPrevCount() == 0) {
        Common::ScrFade::GetInstancePtr()->SetDuration(kFadeTime);
        Common::ScrFade::GetInstancePtr()->StartFadeIn();
        m_sound.PlayBgm(0);
        m_sound.PlaySe(0);
    }
    if (Common::ScrFade::GetInstancePtr()->IsFadeInFinished()) {
        m_scenario.Open(-1);
        SetState(&Archive::StateSelect);
    }
}

void Archive::StateLeave() {
    if (GetPrevCount() == 0) {
        g_1415681d0->GetTitle()->SetTitleEnd();
        m_title_shown = 0;
        Common::ScrFade::GetInstancePtr()->SetDuration(kFadeTime);
        Common::ScrFade::Color color;
        color.rgba = 0xff000000;
        Common::ScrFade::GetInstancePtr()->SetColor(color);
        Common::ScrFade::GetInstancePtr()->StartFadeOut();
        m_sound.StopBgm(static_cast<int>(kBgmStopTime / Common::GetRenderFrameRate()));
    }
    if (Common::ScrFade::GetInstancePtr()->IsFadeOutFinished() && m_sound.IsStopped()) {
        SetState(&Archive::StateEnd);
    }
}

void Archive::StateFadeOut() {
    if (Common::ScrFade::GetInstancePtr()->IsFadeOutFinished()) SetState(&Archive::StateLoad);
}

void Archive::StateLoad() {
    if (GetPrevCount() == 0) {
        m_back.Request();
        m_scenario.Request();
        m_menu.Request();
        m_sound.Request();
    }
    if (m_back.IsLoaded() && m_scenario.IsLoaded() && m_menu.IsLoaded() && m_sound.IsLoaded()) {
        m_back.Create();
        m_sound.Create();
        m_scenario.SetSound(&m_sound);
        SetState(&Archive::StateFadeIn);
    }
}

void Archive::Update() {
    Single::Update();
    if (m_finished == 0) {
        m_back.Update(Common::GetFrameDelta());
        Menu::OggyBase& ui = m_scenario;
        ui.vf09(Common::GetFrameDelta());
        m_menu.Update(Common::GetFrameDelta());
        if (Common::IsLastFrameworkFrame()) {
            RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(
                                Common::JobManager::GetInstancePtr()->GetSection(0x17)),
                            this, &Archive::DrawJob, nullptr);
        }
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
