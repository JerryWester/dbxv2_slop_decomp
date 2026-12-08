#include "XG/ManualEvent.h"
#include <windows.h>

namespace XG {

void ManualEvent::Pulse() { PulseEvent(m_handle); }
void ManualEvent::Reset() { ResetEvent(m_handle); }

}  // namespace XG
