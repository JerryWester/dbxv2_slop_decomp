#include "Game/Sound/System.h"
#include "Game/Sound/Handle.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Monitor.h"
#include "XG/Heap.h"
#include "ao/System.h"

namespace XG { namespace Game { namespace Sound {
// Existing shared sound monitor at 0x141587aa0.
extern Monitor g_sound_monitor;
// Opaque game-side entry points; names and owning APIs remain unreviewed.
extern int sub_140043140(Handle* handle);
extern int sub_1400433d0(Handle* handle);
extern void sub_1403644c0(System* system);
extern "C" void sub_14099c4e8();

void System::UpdateIfReady() {
    if (m_initialized != 0 && Common::GetFrameDelta() > 0.0f) Update();
}
void System::Update() {
    sub_14099c4e8();
    MonitorLock lock(g_sound_monitor);
    sub_1403644c0(this);
    for (auto it = m_handles.begin(); m_handles.end() != it;) {
        Handle* handle = *it;
        handle->UpdateFade();
        if (sub_1400433d0(handle) == 0) { ++it; continue; }
        if (handle->GetPlayerValue() != 0) { ++it; continue; }
        m_retired.push_back(handle);
        it = m_handles.erase(it);
    }
    for (auto it = m_retired.begin(); m_retired.end() != it;) {
        Handle* handle = *it;
        if (!handle->IsStopped()) { ++it; continue; }
        std::ptrdiff_t i = 0;
        PlayerSlot* slot = m_players;
        for (; i < 0x100; ++i, ++slot) {
            if (slot->player == handle->GetPlayer()) {
                if (--slot->references <= 0) {
                    slot->player = nullptr;
                    slot->bank = -1;
                    slot->unknown0c = 0;
                    slot->references = 0;
                }
                break;
            }
        }
        delete handle;
        it = m_retired.erase(it);
    }
    int muted = ao::System::GetInstance()->vf06() != 0;
    if (muted) {
        if (m_muted == 0) {
            m_muted = 1;
            for (auto it = m_handles.begin(); it != m_handles.end(); ++it) (*it)->SetMuted(1);
        }
    } else if (m_muted == 1) {
        m_muted = 0;
        for (auto it = m_handles.begin(); it != m_handles.end(); ++it) (*it)->SetMuted(0);
    }
}
Handle* System::GetHandle(int index) {
    Handle* result = nullptr;
    MonitorLock lock(g_sound_monitor);
    if (static_cast<int>(m_handles.size()) > index) result = m_handles[index];
    return result;
}
Handle* System::FindHandle(int cue) {
    for (auto it = m_handles.begin(); m_handles.end() != it; ++it)
        if (sub_140043140(*it) == cue) return *it;
    return nullptr;
}
std::size_t System::GetHandleCount() const { return m_handles.size(); }
float System::GetCategoryVolume(int category) const {
    if (category < 0) return 1.0f;
    return m_category_volumes[category];
}
int System::IsBankLoaded(int bank) const { return m_banks[bank] != nullptr; }
int System::AreAllHandlesStopped() {
    MonitorLock lock(g_sound_monitor);
    for (auto it = m_handles.begin(); m_handles.end() != it; ++it)
        if (!(*it)->IsStopped()) return 0;
    return 1;
}
}}}
