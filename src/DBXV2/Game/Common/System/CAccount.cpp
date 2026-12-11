#include "Game/Common/System/CAccount.h"
#include "Drv/Drv.h"
#include "XG/Heap.h"
#include "ao/Account.h"
#include "ao/TrophyManager.h"
#include "Game/System/UserLog.h"

// Save-data owner (dat_1415681a8) and the player data manager (dat_141568310).
extern unsigned char* g_1415681a8;
extern void* g_141568310;

void nt_savesync_140869120(void* a, void* b, void* c, void* d);
void* sub_140828b80(void* manager);
void* sub_14082da20(void* data);
void sub_14082cd90(void* obj, void* src);
void sub_140828d30(void* manager);

// GUESS: service returned by sub_140823ec0; Terminate calls its slot 2.
class Service823ec0 {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
};
Service823ec0* sub_140823ec0();

namespace XG {
namespace Game {
namespace Common {
namespace System {

Account* CAccount::s_instance;

void CAccount::Create() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW CAccount();
}

void CAccount::Destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}

CAccount::~CAccount() {
    if (m_initialized != 0) {
        m_busy = 0;
        SetProc(nullptr);
        m_unk70 = 0;
        m_unk74 = -1;
        if (m_unk78 != nullptr) {
            delete m_unk78;
            m_unk78 = nullptr;
        }
        if (m_unk80 != nullptr) {
            delete m_unk80;
            m_unk80 = nullptr;
        }
        if (m_unk88 != nullptr) {
            delete m_unk88;
            m_unk88 = nullptr;
        }
        m_initialized = 0;
    }
    if (m_unkc8 != nullptr) {
        delete m_unkc8;
        m_unkc8 = nullptr;
    }
    if (m_unke8 != nullptr) {
        delete m_unke8;
        m_unke8 = nullptr;
    }
    if (m_unkc0 != nullptr) {
        delete m_unkc0;
        m_unkc0 = nullptr;
    }
    if (m_unkd8 != nullptr) {
        delete m_unkd8;
        m_unkd8 = nullptr;
    }
    if (m_file != nullptr) {
        ReleaseFile(m_file);
        m_file = nullptr;
    }
    m_unkf4 = 0;
    m_unkf8 = 0;
}

void CAccount::Terminate() {
    ao::TrophyManager::GetInstance()->Finalize();
    ao::Account::GetInstance()->ClearUser();
    sub_140828d30(g_141568310);
    if (m_unk78 != nullptr) {
        delete m_unk78;
        m_unk78 = nullptr;
    }
    if (m_unk80 != nullptr) {
        delete m_unk80;
        m_unk80 = nullptr;
    }
    if (m_unk88 != nullptr) {
        delete m_unk88;
        m_unk88 = nullptr;
    }
    if (m_unkc8 != nullptr) {
        delete m_unkc8;
        m_unkc8 = nullptr;
    }
    if (m_unke8 != nullptr) {
        delete m_unke8;
        m_unke8 = nullptr;
    }
    if (m_unkc0 != nullptr) {
        delete m_unkc0;
        m_unkc0 = nullptr;
    }
    m_unk70 = 0;
    sub_140823ec0()->vf02();
    if (m_unkd8 != nullptr) {
        delete m_unkd8;
        m_unkd8 = nullptr;
    }
    if (m_file != nullptr) {
        ReleaseFile(m_file);
        m_file = nullptr;
    }
    m_unkf4 = 0;
    m_unkf8 = 0;
    XG::Game::System::UserLog::Send(14, 1, 0, 0);
}

void CAccount::Reset() {
    if (m_initialized != 0) {
        m_busy = 0;
        SetProc(nullptr);
        m_unk70 = 0;
        m_unk74 = -1;
        if (m_unk78 != nullptr) {
            delete m_unk78;
            m_unk78 = nullptr;
        }
        if (m_unk80 != nullptr) {
            delete m_unk80;
            m_unk80 = nullptr;
        }
        if (m_unk88 != nullptr) {
            delete m_unk88;
            m_unk88 = nullptr;
        }
        m_initialized = 0;
    }
    if (m_unkc8 != nullptr) {
        delete m_unkc8;
        m_unkc8 = nullptr;
    }
    if (m_unke8 != nullptr) {
        delete m_unke8;
        m_unke8 = nullptr;
    }
    if (m_unkc0 != nullptr) {
        delete m_unkc0;
        m_unkc0 = nullptr;
    }
    if (m_unkd8 != nullptr) {
        delete m_unkd8;
        m_unkd8 = nullptr;
    }
    if (m_file != nullptr) {
        ReleaseFile(m_file);
        m_file = nullptr;
    }
    m_unkf4 = 0;
    m_unkf8 = 0;
}

void CAccount::Initialize() {
    Reset();
    m_initialized = 1;
}

int CAccount::IsPadConnected(int active) {
    ao::Account* account = ao::Account::GetInstance();
    int pad;
    if (active == 0) {
        pad = account->GetUserId();
    } else {
        pad = account->GetActivePadIndex();
    }
    if (pad >= 0 && XG::Drv::Pad::GetStatus(pad) == 1) {
        return 1;
    }
    return 0;
}

int CAccount::HasPendingUnk70() {
    if (IsBusy() == 0 && m_unk70 != 0) {
        return 1;
    }
    return 0;
}

void CAccount::StartProcess8380() {
    if (m_busy == 0) {
        m_busy = 1;
        m_result = 0;
        m_unke0 = 0;
        SetProc(&CAccount::Proc8380);
    }
}

void CAccount::StartProcess84e0() {
    if (m_busy == 0) {
        m_busy = 1;
        m_result = 0;
        m_unke0 = 0;
        SetProc(&CAccount::Proc84e0);
    }
}

void CAccount::SaveSync() {
    if (*reinterpret_cast<int*>(g_1415681a8 + 0x254458) == 0) {
        return;
    }
    if (m_busy != 0) {
        m_monitor.Lock();
        nt_savesync_140869120(g_1415681a8 + 0x12a260, g_1415681a8 + 0x1a55f0, g_1415681a8 + 0x1daa78,
                              g_1415681a8 + 0x209458);
        m_result = 1;
        m_monitor.Unlock();
        return;
    }
    SetResult(0);
    if (m_unke0 != 0) {
        m_monitor.Lock();
        nt_savesync_140869120(g_1415681a8 + 0x12a260, g_1415681a8 + 0x1a55f0, g_1415681a8 + 0x1daa78,
                              g_1415681a8 + 0x209458);
        m_result = 1;
        m_monitor.Unlock();
        return;
    }
    m_unke0 = m_unkf0 == 0;
    nt_savesync_140869120(g_1415681a8 + 0x68, g_1415681a8 + 0x7b3f8, g_1415681a8 + 0xb0880,
                          g_1415681a8 + 0xdf260);
    m_busy = 1;
    SetProc(&CAccount::Proc8a20);
}

void CAccount::StartProcess8d80() {
    if (m_busy != 0) {
        SetResult(1);
        return;
    }
    SetResult(0);
    sub_14082cd90(sub_14082da20(sub_140828b80(g_141568310)), g_1415681a8 + 0x254780);
    m_busy = 1;
    SetProc(&CAccount::Proc8d80);
}

int CAccount::GetUnkF8() const {
    return m_unkf8;
}

int CAccount::GetUnkF4() const {
    return m_unkf4;
}

int CAccount::GetUnkF4F8() const {
    return m_unkf8 + m_unkf4;
}

int CAccount::IsUserReady() {
    if (IsBusy() == 0 && ao::Account::GetInstance()->GetUserId() >= 0) {
        return 1;
    }
    return 0;
}

void CAccount::StartProcess8910() {
    if (m_unk78 != nullptr) {
        delete m_unk78;
        m_unk78 = nullptr;
    }
    m_unk90 = 0;
    m_busy = 1;
    SetProc(&CAccount::Proc8910);
}

void CAccount::SetUnkF8(int value) {
    m_unkf8 = value;
}

void CAccount::StartUserCheck(int user) {
    m_unk74 = user;
    m_unk70 = 0;
    m_unkf0 = 1;
    if (m_unk78 != nullptr) {
        delete m_unk78;
        m_unk78 = nullptr;
    }
    m_unk90 = 0;
    m_unkf4 = 0;
    m_unkf8 = 0;
    m_busy = 1;
    SetProc(&CAccount::Proc8f00);
}

void CAccount::Update() {
    if (IsInitialized()) {
        Exec(0);
    }
}

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
