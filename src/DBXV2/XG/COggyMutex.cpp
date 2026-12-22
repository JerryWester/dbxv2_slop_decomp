#include "XG/COggyMutex.h"
#include "XG/Heap.h"

namespace XG {

COggyMutex::COggyMutex() {}

inline COggyMutex::~COggyMutex() {}

// The locker takes the monitor itself; it does not call COggyMutex::Lock.
COggyMutexLocker::COggyMutexLocker(COggyMutex* mutex) : m_mutex(nullptr) {
    mutex->m_monitor.Lock();
    m_mutex = mutex;
}

inline COggyMutexLocker::~COggyMutexLocker() {
    if (m_mutex) {
        m_mutex->m_monitor.Unlock();
        m_mutex = nullptr;
    }
}

}  // namespace XG
