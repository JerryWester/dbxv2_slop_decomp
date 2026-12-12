#include "Afx/AppEvent.h"

// Retail calls the one copy that every pointer list of the DLL shares.
extern template std::list<XG::Afx::IEvent*>::~list() noexcept;

namespace XG {
namespace Afx {

typedef std::list<IEvent*>::iterator EventIterator;
typedef std::list<IEvent*>::reverse_iterator EventReverseIterator;

AppEvent::AppEvent() : m_locked(0) {}
AppEvent::~AppEvent() {}

void AppEvent::LockEvent() { m_locked = 1; }
void AppEvent::UnlockEvent() { m_locked = 0; }
int AppEvent::IsLocked() const { return m_locked; }

void AppEvent::AddEvent(IEvent* event) {
    if (!m_locked) m_events.push_back(event);
}

void AppEvent::RemoveEvent(IEvent* event) { m_events.remove(event); }

void AppEvent::RemoveAllEvent() {
    for (EventReverseIterator it = m_events.rbegin(); it != m_events.rend(); ++it) {
        if (*it) delete *it;
    }
    m_events.clear();
}

// Start-up and per-frame events go to the listeners in registration order
// (stopping at the first error); the closing ones go in reverse.

ErrorCode AppEvent::OnInitProfile(Profile& profile) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) {
        ErrorCode error = (*it)->OnInitProfile(profile);
        if (error) return error;
    }
    return ErrorCode();
}

ErrorCode AppEvent::OnInitialize() {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) {
        ErrorCode error = (*it)->OnInitialize();
        if (error) return error;
    }
    return ErrorCode();
}

void AppEvent::OnBoot(Mode mode, int arg) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) (*it)->OnBoot(mode, arg);
}

void AppEvent::OnUpdate(Mode mode) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) (*it)->OnUpdate(mode);
}

void AppEvent::OnPostUpdate() {
    for (EventReverseIterator it = m_events.rbegin(); it != m_events.rend(); ++it) (*it)->OnPostUpdate();
}

void AppEvent::OnPostRender() {
    for (EventReverseIterator it = m_events.rbegin(); it != m_events.rend(); ++it) (*it)->OnPostRender();
}

void AppEvent::OnSync() {
    for (EventReverseIterator it = m_events.rbegin(); it != m_events.rend(); ++it) (*it)->OnSync();
}

void AppEvent::OnReset(Mode mode) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) (*it)->OnReset(mode);
}

void AppEvent::OnFinalize() {
    for (EventReverseIterator it = m_events.rbegin(); it != m_events.rend(); ++it) (*it)->OnFinalize();
}

void AppEvent::OnLostDevice() {
    for (EventReverseIterator it = m_events.rbegin(); it != m_events.rend(); ++it) (*it)->OnLostDevice();
}

ErrorCode AppEvent::OnResetDevice() {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) {
        ErrorCode error = (*it)->OnResetDevice();
        if (error) return error;
    }
    return ErrorCode();
}

void AppEvent::OnChangeInputDevice(bool pad) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) (*it)->OnChangeInputDevice(pad);
}

ErrorCode AppEvent::OnSaveProfile(Profile& profile) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) {
        ErrorCode error = (*it)->OnSaveProfile(profile);
        if (error) return error;
    }
    return ErrorCode();
}

void AppEvent::OnDropFiles(const DropFileInfo& info) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) (*it)->OnDropFiles(info);
}

int AppEvent::OnPreTranslateMessage(MSG* msg) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) {
        if ((*it)->OnPreTranslateMessage(msg)) return 1;
    }
    return 0;
}

int AppEvent::OnWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    for (EventIterator it = m_events.begin(); it != m_events.end(); ++it) (*it)->OnWindowMessage(hwnd, msg, wp, lp);
    return 0;
}

}  // namespace Afx
}  // namespace XG
