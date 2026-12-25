#include "Game/Menu/Main.h"
#include "Game/Menu/MenuListenerJob.h"
#include "Game/Menu/TitleCmn.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Scene.h"
#include "Game/Menu/Character.h"
#include "Game/Menu/CmnBg.h"
#undef AddJob  // winspool.h

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);

namespace std {
extern template void vector<XG::Game::Menu::Character*>::_Tidy();
}

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {
namespace Menu {

Main::Main()
    : m_unk20(0),
      m_unk24(0),
      m_unk28(0),
      m_unk2c(0),
      m_unk30(0),
      m_unk34(1),
      m_unk38(0),
      m_unk3c(0),
      m_unk40(0),
      m_unk48(0),
      m_unk4c(0),
      m_unk50(nullptr),
      m_unk58(nullptr),
      m_unk60(0),
      m_unk68(nullptr),
      m_unk70(nullptr),
      m_unk78(nullptr),
      m_unk80(nullptr),
      m_unk88(nullptr),
      m_unk90(nullptr),
      m_unk98(nullptr),
      m_unka0(nullptr),
      m_unka8(nullptr),
      m_unkb0(nullptr),
      m_unkb8(60.0f),
      m_unkbc(0),
      m_unkc0(nullptr),
      m_unkc8(0),
      m_unk180(nullptr),
      m_chara_files188(1),
      m_unk5c8(0),
      m_unk5d0(nullptr),
      m_unk5d8(nullptr),
      m_sub5e0(nullptr),
      m_obj5e8(nullptr),
      m_listener5f0(nullptr),
      m_listener5f8(nullptr),
      m_vec600(Eva::EmMathConst::vZero),
      m_vec610(Eva::EmMathConst::vZero),
      m_offset_duration620(0.0f),
      m_offset_time624(0.0f),
      m_unk628(nullptr),
      m_sub630(nullptr),
      m_chara_files638(2),
      m_ref658(nullptr),
      m_ref660(nullptr),
      m_unk668(nullptr),
      m_monitor(0) {
    m_vec5b0.reserve(10);
    if (m_sub5e0 == nullptr) {
        m_sub5e0 = new (nullptr, -1, nullptr) MenuSub5E0();
    }
}

Main::~Main() {
    if (m_sub5e0 != nullptr) {
        delete m_sub5e0;
        m_sub5e0 = nullptr;
    }

    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }

    if (m_obj5e8 != nullptr) {
        m_obj5e8->Finalize();
    }
    m_unk2c = 0;
    if (m_obj5e8 != nullptr) {
        delete m_obj5e8;
        m_obj5e8 = nullptr;
    }

    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr) {
            delete m_vec5b0[i];
            m_vec5b0[i] = nullptr;
        }
    }
    m_vec5b0.clear();

    CleanupBootAndCamera();

    if (m_ref660 != nullptr) {
        m_ref660->Release();
    }
    m_ref660 = nullptr;

    if (m_ref658 != nullptr) {
        m_ref658->Release();
    }
    m_ref658 = nullptr;

    Battle::ReleaseCharacterFiles(&m_chara_files638);

    if (m_sub630 != nullptr) {
        delete m_sub630;
        m_sub630 = nullptr;
    }
}

void Main::DeleteCharacter(int entry) {
    const int index = FindCharacter(entry);
    if (index < 0) return;
    if (m_vec5b0[index] != nullptr) {
        delete m_vec5b0[index];
        m_vec5b0[index] = nullptr;
    }
    m_vec5b0[index] = nullptr;
    for (unsigned int i = 0; i < m_vec5b0.size(); ++i) {
        if (m_vec5b0[i] != nullptr) return;
    }
    m_vec5b0.clear();
}

void Main::DeleteCharacters() {
    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr) {
            delete m_vec5b0[i];
            m_vec5b0[i] = nullptr;
        }
    }
    m_vec5b0.clear();
}

void Main::DeleteBackground() {
    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }
    if (m_obj5e8 != nullptr) m_obj5e8->Finalize();
    m_unk2c = 0;
    if (m_obj5e8 != nullptr) {
        delete m_obj5e8;
        m_obj5e8 = nullptr;
    }
}

void Main::DeleteTitle() {
    if (m_unk628 != nullptr) {
        delete m_unk628;
        m_unk628 = nullptr;
    }
}

void Main::DeleteTtlTitle() {
    if (m_sub630 != nullptr) {
        delete m_sub630;
        m_sub630 = nullptr;
    }
}

Character* Main::GetCharacter(int index) {
    if (m_vec5b0.size() <= static_cast<unsigned int>(index)) return nullptr;
    return m_vec5b0[index];
}

int Main::GetCharacterNum() { return static_cast<int>(m_vec5b0.size()); }

CmnBg* Main::GetBackground() { return m_obj5e8; }

void Main::GetOffset(float* x, float* y, float* duration) {
    *x = m_vec610.x;
    *y = m_vec610.y;
    *duration = m_offset_duration620;
}

MenuRefObj* Main::GetRef660() { return m_ref660; }

MenuRefObj* Main::GetRef658() { return m_ref658; }

MenuSub5E0* Main::GetTexts() { return m_sub5e0; }

TitleCmn* Main::GetTitle() { return m_unk628; }

TtlMenuCommonTitle* Main::GetTtlTitle() {
    if (m_sub630 != nullptr) return m_sub630->GetTitle();
    return nullptr;
}

void* Main::sub_140668cf0() {
    if (m_sub630 != nullptr) return m_sub630->sub_1408d4570();
    return nullptr;
}

const wchar_t* Main::GetTtlText(const wchar_t* key, int flags) {
    if (m_sub630 != nullptr) return m_sub630->GetText(key, flags);
    return nullptr;
}

void Main::CreateBackground() {
    if (m_obj5e8 == nullptr) m_obj5e8 = new (nullptr, -1, nullptr) CmnBg();
}

void Main::CreateTitle() {
    if (m_unk628 == nullptr) m_unk628 = new (nullptr, -1, nullptr) TitleCmn(1, 0);
}

void Main::CreateTtlTitle() {
    if (m_sub630 == nullptr) m_sub630 = new (nullptr, -1, nullptr) MenuSub630();
}

int Main::IsBackgroundPlaying() {
    if (m_obj5e8 == nullptr) return 0;
    return m_obj5e8->IsPlaying();
}

int Main::IsOffsetReached() { return m_offset_time624 / m_offset_duration620 >= 1.0f; }

int Main::GetUnk28() {
    MonitorLock lock(m_monitor);
    return m_unk28;
}

void Main::FinalizeBackground() {
    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }
    if (m_obj5e8 != nullptr) m_obj5e8->Finalize();
    m_unk2c = 0;
}

void Main::LoadBackground(int kind, int unk2c) {
    if (m_obj5e8->GetKind() == kind) return;
    m_unk2c = unk2c;
    m_obj5e8->Load(kind);
    AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x14)), this, &Main::WaitBackground, nullptr);
}

int Main::FindCharacter(int entry) {
    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr && m_vec5b0[i]->GetEntry() == entry) return i;
    }
    return -1;
}

void Main::SetOffset(float x, float y, float frames) {
    if (m_offset_duration620 != 0.0f) {
        const float rate = m_offset_time624 / m_offset_duration620;
        Eva::EmVector ratio;
        ratio.v = _mm_set1_ps(rate < 1.0f ? rate : 1.0f);
        m_vec600 = ratio * (m_vec610 - m_vec600) + m_vec600;
    } else {
        m_vec600 = m_vec610;
    }
    m_vec610.x = x;
    m_vec610.y = y;
    m_offset_duration620 = Common::GetFrameDelta() * frames;
    m_offset_time624 = 0.0f;
    const Eva::EmVector offset = m_offset_duration620 == 0.0f ? m_vec610 : m_vec600;
    Singleton<Common::Scene>::GetInstancePtr()->SetProjectionOffset(offset.x, offset.y);
}

void Main::sub_140669800() {
    if (m_unk48 != 0 && m_unk24 != 0) sub_14066a270();
}

void Main::UpdateTitle() {
    if (m_unk628 != nullptr) {
        const float delta = Common::GetFrameDelta();
        m_unk628->vf09(delta);
    }
}

void Main::UpdateTtlTitle() {
    if (m_sub630 != nullptr) m_sub630->Update(Common::GetFrameDelta());
}

void Main::DrawBackground(Job::HandlePrefix* job) {
    if (m_unk20 != 0) {
        int is_drawn;
        {
            MonitorLock lock(m_monitor);
            is_drawn = m_unk28;
        }
        if (is_drawn == 0) return;
    } else if (m_unk2c != 0) {
        return;
    }
    if (m_unk34 == 0) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    m_obj5e8->Draw(context, nullptr);
    device->PopPriority();
}

void Main::UpdateBackground(Job::HandlePrefix*) { m_obj5e8->Update(Common::GetFrameDelta()); }

void Main::WaitBackground(Job::HandlePrefix* job) {
    if (m_obj5e8 == nullptr) {
        Remove(job);
        return;
    }
    if (!m_obj5e8->Setup()) return;
    m_obj5e8->Play();
    if (m_listener5f0 == nullptr) {
        m_listener5f0 = AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x14)), this, &Main::UpdateBackground, nullptr);
    }
    if (m_listener5f8 == nullptr) {
        m_listener5f8 = AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this, &Main::DrawBackground, nullptr);
    }
    Remove(job);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
