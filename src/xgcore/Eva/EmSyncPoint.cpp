#include "Eva/EmSyncPoint.h"
#include <windows.h>

namespace XG {
namespace Eva {

static_assert(sizeof(EmSyncPoint) == 8, "thread-owned event extent");

void EmSyncPoint::Wait(unsigned int milliseconds) {
    if (WaitForSingleObject(m_handle, milliseconds) == WAIT_OBJECT_0) {
        ResetEvent(m_handle);
    }
}

}  // namespace Eva
}  // namespace XG
