#include "Eva/EmSyncPoint.h"
#include <windows.h>

namespace XG {
namespace Eva {

EmSyncPoint::EmSyncPoint() {
    m_handle = CreateEventW(nullptr, TRUE, FALSE, nullptr);
}

void EmSyncPoint::Wait() {
    if (WaitForSingleObject(m_handle, INFINITE) == WAIT_OBJECT_0) {
        ResetEvent(m_handle);
    }
}

void EmSyncPoint::Wait(unsigned int milliseconds) {
    if (WaitForSingleObject(m_handle, milliseconds) == WAIT_OBJECT_0) {
        ResetEvent(m_handle);
    }
}

}  // namespace Eva
}  // namespace XG
