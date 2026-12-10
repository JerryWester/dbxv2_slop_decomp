#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

// Partial handle-wrapper ABI; complete size and copy policy remain unreviewed.
class XGCORE_API EmSyncPoint {
public:
    EmSyncPoint();
    void Wait();
    void Wait(unsigned int milliseconds);

    // Declaration-only exports folded with wrappers in other TUs.
    ~EmSyncPoint();  // Semaphore destructor: CloseHandle.
    void Notify();  // Event::Signal: SetEvent.
    void NotifyAll();  // ManualEvent::Pulse: PulseEvent.

private:
    void* m_handle;  // 0x00
};

}  // namespace Eva
}  // namespace XG
