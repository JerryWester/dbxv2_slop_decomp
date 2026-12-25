#include "XG/Heap.h"
#include "Game/Menu/WaitInstall.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/KeyboardSystem.h"
#include "Game/Common/Pad/CSystem.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {
// Retail expands the helper's destructor here, as in TitlePV.
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

namespace Game {
namespace Menu {
int sub_1402b93e0();  // pad button that confirms

enum {
    kScanEnter = 0x1c,
    kScanSpace = 0x39,
};

WaitInstall::WaitInstall() {
    m_is_finished60 = 1;
    m_update_job68 = nullptr;
    m_draw_job70 = nullptr;
    m_player78 = nullptr;
    SetState(nullptr);
}

WaitInstall::~WaitInstall() {
    Finish();
}

int WaitInstall::IsFinished() {
    return m_is_finished60;
}

void WaitInstall::Finish() {
    m_is_finished60 = 1;
    if (m_player78 != nullptr) {
        delete m_player78;
        m_player78 = nullptr;
    }
    Clear();
    m_update_job68 = nullptr;
    m_draw_job70 = nullptr;
    SetState(nullptr);
}

void WaitInstall::Start() {
    Finish();
    m_player78 = XG_NEW Common::CmnDemoPlayer();
    if (m_player78 == nullptr) {
        return;
    }
    m_is_finished60 = 0;
    SetState(&WaitInstall::StateStart);
    m_update_job68 = RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x13)), this,
        &WaitInstall::Update, nullptr);
}

void WaitInstall::Update(Job::HandlePrefix*) {
    SingleBase::Update();
}

void WaitInstall::Draw(Job::HandlePrefix* job) {
    Eva::EmDraw::GetInstance()->GetContext(job->GetContextId())->GetGeDeviceContext();
}

void WaitInstall::StateStart() {
    GetPrevCount();
    SetState(&WaitInstall::StateLoad);
}

void WaitInstall::StateLoad() {
    if (GetPrevCount() == 0) {
        m_player78->sub_1402b06c0("A00_01/A00_01", 3, 0);
    }
    if (m_player78->sub_1401d0e60()) {
        SetState(&WaitInstall::StatePlay);
    }
}

void WaitInstall::StatePlay() {
    if (GetPrevCount() == 0) {
        m_player78->sub_1402b0fd0();
        m_draw_job70 = RegisterJob(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this,
            &WaitInstall::Draw, nullptr);
    } else if (m_player78->sub_1402b0fb0() || Common::Pad::FindPadPressed(sub_1402b93e0() | 0x800000) >= 0 ||
               Common::Keyboard::IsPressed(0, kScanEnter) || Common::Keyboard::IsPressed(0, kScanSpace)) {
        Job::HandlePrefix* job = m_draw_job70;
        job->Detach();
        m_jobs.remove(job);
        m_draw_job70 = nullptr;
        SetState(&WaitInstall::StateEnd);
    }
}

void WaitInstall::StateEnd() {
    m_player78->sub_1402b0440();
    Finish();
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
