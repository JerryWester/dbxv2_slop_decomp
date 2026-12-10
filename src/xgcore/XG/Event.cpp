#include "XG/Event.h"
#include <windows.h>

namespace XG {

Event::Event() : m_handle(CreateEventW(nullptr, FALSE, FALSE, nullptr)) {}

void Event::Signal() { SetEvent(m_handle); }

ErrorCode Event::Wait() {
    WaitForSingleObject(m_handle, INFINITE);
    return kErrorCode_Success;
}

}  // namespace XG
