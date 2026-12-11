#include "ao/TrophyManager.h"
#include "ao/Account.h"
#include "XG/Heap.h"

namespace XG {
namespace ao {

namespace TrophyExternal {
int IsTrophyDisabled(int mode);
void InitTrophyLibrary(int mode);
int CreateTrophyContext(int* out_ctx, int user_id, int p3, int p4);
int DestroyTrophyContext(int ctx);
int CreateTrophyHandle(int* out_handle);
int DestroyTrophyHandle(int handle);
int RegisterTrophyContext(int ctx, int handle, int flags);
int UnlockTrophy(int ctx, int handle, int trophy_id, int* out_platinum_id);
}  // namespace TrophyExternal

TrophyManager* TrophyManager::s_instance = nullptr;

inline CTrophyManager::CTrophyManager()
    : m_setup_ok(0)
    , m_ready(0)
    , m_context(-1)
    , m_pending_trophies() {
}

inline CTrophyManager::~CTrophyManager() {
    if (TrophyExternal::IsTrophyDisabled(0) == 0) {
        RequestStop(0);
        Wait(0);
        TrophyExternal::DestroyTrophyContext(m_context);
        m_setup_ok = 0;
        m_ready = 0;
        m_context = -1;
        m_mutex.Lock();
        m_pending_trophies.reset();
        m_mutex.Unlock();
    }
}

void TrophyManager::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW CTrophyManager();
}

void TrophyManager::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

TrophyManager* TrophyManager::GetInstance() {
    return s_instance;
}

void CTrophyManager::Initialize() {
    if (TrophyExternal::IsTrophyDisabled(0) == 0 && m_setup_ok == 0 && m_ready == 0) {
        TrophyExternal::InitTrophyLibrary(0);
        SetProc(&CTrophyManager::procSetup);
    }
}

int CTrophyManager::IsReady() const {
    if (TrophyExternal::IsTrophyDisabled(0) != 0) {
        return 1;
    }
    return m_ready;
}

void CTrophyManager::Finalize() {
    if (TrophyExternal::IsTrophyDisabled(0) == 0) {
        RequestStop(0);
        Wait(0);
        TrophyExternal::DestroyTrophyContext(m_context);
        m_setup_ok = 0;
        m_ready = 0;
        m_context = -1;
        m_mutex.Lock();
        m_pending_trophies.reset();
        m_mutex.Unlock();
    }
}

void CTrophyManager::Unlock(int id) {
    if (TrophyExternal::IsTrophyDisabled(0) == 0) {
        m_mutex.Lock();
        m_pending_trophies.set(id);
        m_mutex.Unlock();
    }
}

void CTrophyManager::procSetup(int arg) {
    (void)arg;
    if (GetCount() == 0) {
        SetThreadFunc(&CTrophyManager::threadSetup);
        Start(0, kThreadPriority_BelowNormal, 0x4000);
    }
    if (IsFinished(0)) {
        m_ready = 1;
        if (m_setup_ok != 0) {
            SetProc(&CTrophyManager::procMain);
        } else {
            SetProc(nullptr);
        }
    }
}

void CTrophyManager::procMain(int arg) {
    (void)arg;
    if (IsFinished(0)) {
        m_mutex.Lock();
        bool has_pending = m_pending_trophies.any();
        m_mutex.Unlock();
        if (has_pending) {
            SetThreadFunc(&CTrophyManager::threadUnlock);
            Start(0, kThreadPriority_BelowNormal, 0x4000);
        }
    }
}

void CTrophyManager::threadSetup() {
    int user_id = Account::GetInstance()->GetUserId2();
    if (TrophyExternal::CreateTrophyContext(&m_context, user_id, 0, 0) == 0) {
        int handle;
        if (TrophyExternal::CreateTrophyHandle(&handle) != 0) {
            TrophyExternal::DestroyTrophyHandle(handle);
        }
        if (TrophyExternal::RegisterTrophyContext(m_context, handle, 0) == 0) {
            TrophyExternal::DestroyTrophyHandle(handle);
            m_setup_ok = 1;
        } else {
            TrophyExternal::DestroyTrophyHandle(handle);
            m_setup_ok = 0;
        }
    }
}

void CTrophyManager::threadUnlock() {
    const int kTrophyIds[60] = {
         1,  2,  3,  4,  5,  6,  7,  8,  9, 10,
        11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
        21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
        31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
        41, 42, 43, 44, 45, 46, 47, 48, 49, 50,
        51, 52, 53, 54, 55, 56, 57, 58, 59, 60,
    };

    m_mutex.Lock();
    bool has_pending = m_pending_trophies.any();
    m_mutex.Unlock();
    if (!has_pending) {
        return;
    }

    int idx = -1;
    m_mutex.Lock();
    for (int i = 0; i < 60; ++i) {
        if (m_pending_trophies.test(i)) {
            idx = i;
            break;
        }
    }
    m_pending_trophies.reset(idx);
    m_mutex.Unlock();

    if (idx != -1) {
        int handle;
        if (TrophyExternal::CreateTrophyHandle(&handle) == 0) {
            int platinum_id;
            TrophyExternal::UnlockTrophy(m_context, handle, kTrophyIds[idx], &platinum_id);
            TrophyExternal::DestroyTrophyHandle(handle);
        }
    }
}

}  // namespace ao
}  // namespace XG
