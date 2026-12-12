// XG::Game::Common::System::ResetManager
#include "XG/Heap.h"
#include "Game/Common/System/ResetManager.h"

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);

namespace XG {
namespace Game {
namespace Common {

struct ScrFade141568230 {
    int IsFadeFinished();        // 0x1402c50e0
    void SetColor(int color);    // 0x14017ab20
    void SetFlag(int flag);      // 0x14007d760
    int IsActive();              // 0x1401131a0
    int GetType();               // 0x1402a6bb0
    void SetParam(int* param);   // 0x1402c52e0
    void StartFade();            // 0x1402c5340
    void ResetFade();            // 0x1402c5350
};

extern ScrFade141568230* dat_141568230;

namespace System {

ResetManager* ResetManager::s_instance = nullptr;

void ResetManager::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = new (nullptr, -1, nullptr) ResetManager();
}

void ResetManager::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

int ResetManager::GetMode() const {
    return m_state;
}

ResetManager* ResetManager::GetInstance() {
    return s_instance;
}

int ResetManager::IsActive() const {
    return (m_state < 4 && m_disabled == 0) ? 1 : 0;
}

namespace {

inline bool IsResetLocked(Monitor& monitor, const int& lock_count) {
    MonitorLock lock(monitor);
    if (lock_count == 0) {
        return false;
    }
    return true;
}

}  // namespace

int ResetManager::IsResetting() {
    ScrFade141568230* fade = dat_141568230;
    if (IsResetLocked(m_monitor, m_lock_count)) {
        return 0;
    }
    if (m_state < 4 && m_disabled == 0) {
        if (m_state != 2) {
            return fade->IsFadeFinished();
        }
        return 1;
    }
    return 0;
}

void ResetManager::Request(int state) {
    if (m_state >= 4 || state > m_state) {
        m_state = state;
    }
}

void ResetManager::SetDisabled() {
    m_disabled = 1;
}

void ResetManager::SetFinished() {
    if (m_state != 0) {
        ScrFade141568230* fade = dat_141568230;
        fade->SetFlag(0);
        fade->ResetFade();
    }
    m_state = 5;
    m_disabled = 0;
}

void ResetManager::SetPermission(int allow) {
    MonitorLock lock(m_monitor);
    if (allow != 0) {
        if (m_lock_count != 0) {
            --m_lock_count;
        }
    } else {
        ++m_lock_count;
    }
}

void ResetManager::Update() {
    if (m_state == 5 || m_state == 2) {
        return;
    }
    if (IsResetLocked(m_monitor, m_lock_count)) {
        return;
    }
    ScrFade141568230* fade = dat_141568230;
    if (!fade->IsActive() || fade->GetType() == -1) {
        fade->SetColor(0x3f);
        {
            int param = 0;
            if (m_state == 0) {
                param = -1;
            }
            fade->SetParam(&param);
        }
        fade->SetFlag(1);
        fade->StartFade();
    }
}

}  // namespace System
}  // namespace Common
}  // namespace Game
}  // namespace XG
