#pragma once
#include "XG/Api.h"
#include <windows.h>

namespace XG {
namespace Eva {

// Eight-byte handle wrapper; thread allocation confirms its extent.
// Copy/assignment ownership and concurrency semantics remain unreviewed.
class XGCORE_API EmSyncPoint {
public:
    // 0x1800bb890; expanded in the constructor of EmFileSystemImpl (0x180026710).
    EmSyncPoint() { m_handle = CreateEventW(nullptr, TRUE, FALSE, nullptr); }
    void Wait() {
        if (WaitForSingleObject(m_handle, INFINITE) == WAIT_OBJECT_0) {
            ResetEvent(m_handle);
        }
    }
    void Wait(unsigned int milliseconds);

    // Folded export aliases; visible definitions match the thread consumers.
    ~EmSyncPoint() { CloseHandle(m_handle); }
    void Notify() { SetEvent(m_handle); }
    void NotifyAll() { PulseEvent(m_handle); }

private:
    void* m_handle;  // 0x00
};

}  // namespace Eva
}  // namespace XG
