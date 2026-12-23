#include "XG/Heap.h"
#include "Game/Menu/TitlePV.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/JobManager.h"
#include "Job/Functor.h"

namespace XG {
namespace Job {
// Retail expands the helper's destructor here, as in LightContainer.
inline Helper::~Helper() {
    Clear();
}
}  // namespace Job

namespace Game { namespace Menu {
int sub_1402b93e0();          // pad button that confirms
int sub_1402eefb0(int mask);  // pad that pressed one of the buttons, or -1

TitlePV::TitlePV() {
    m_is_loaded60 = 0;
    m_is_released64 = 1;
    m_is_started68 = 0;
    m_update_job70 = nullptr;
    m_draw_job78 = nullptr;
    m_player80 = nullptr;
    SetState(nullptr);
}

TitlePV::~TitlePV() {
    Release();
}

void TitlePV::Release() {
    m_is_released64 = 1;
    m_is_loaded60 = 0;
    if (m_player80 != nullptr) {
        delete m_player80;
        m_player80 = nullptr;
    }
    Clear();
    m_update_job70 = nullptr;
    m_draw_job78 = nullptr;
    SetState(nullptr);
}

void TitlePV::Load(std::string name) {
    Release();
    m_name88 = name;
    m_player80 = XG_NEW Common::CmnDemoPlayer();
    if (m_player80 == nullptr) {
        return;
    }
    m_is_loaded60 = 0;
    m_is_released64 = 0;
    SetState(&TitlePV::StateStart);
    m_update_job70 = RegisterJob(
        reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x13)), this,
        &TitlePV::Update, nullptr);
}

void TitlePV::Play(std::string name) {
    m_is_started68 = 1;
    if (name.empty()) {
        if (m_name88.empty()) {
            Release();
        } else if (m_is_loaded60) {
            SetState(&TitlePV::StatePlay);
        }
        return;
    }
    Load(name);
}

void TitlePV::Update(Job::HandlePrefix*) {
    SingleBase::Update();
}

void TitlePV::Draw(Job::HandlePrefix* job) {
    Eva::EmDraw::GetInstance()->GetContext(job->GetContextId())->GetGeDeviceContext();
}

void TitlePV::StateStart() {
    SetState(&TitlePV::StateLoad);
}

void TitlePV::StateLoad() {
    if (GetPrevCount() == 0) {
        m_player80->sub_1402b06c0(m_name88.c_str(), 3, 0);
    }
    if (m_player80->sub_1401d0e60()) {
        m_is_loaded60 = 1;
        if (m_is_started68) {
            SetState(&TitlePV::StatePlay);
        }
    }
}

void TitlePV::StatePlay() {
    if (!m_is_started68) {
        return;
    }
    if (GetPrevCount() == 0) {
        m_player80->sub_1402b0fd0();
        m_draw_job78 = RegisterJob(
            reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this,
            &TitlePV::Draw, nullptr);
    } else if (m_player80->sub_1402b0fb0() || sub_1402eefb0(sub_1402b93e0() | 0x800000) >= 0) {
        Job::HandlePrefix* job = m_draw_job78;
        job->Detach();
        m_jobs.remove(job);
        m_draw_job78 = nullptr;
        SetState(&TitlePV::StateEnd);
    }
}

void TitlePV::StateEnd() {
    m_player80->sub_1402b0440();
    Release();
}

} }  // namespace Game::Menu
}  // namespace XG
