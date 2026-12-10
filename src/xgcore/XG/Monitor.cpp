#include "XG/Monitor.h"
#include <windows.h>

static_assert(sizeof(CRITICAL_SECTION) == 0x28, "Critical section storage");
static_assert(alignof(CRITICAL_SECTION) == 8, "Critical section alignment");
static_assert(sizeof(XG::Monitor) == sizeof(CRITICAL_SECTION), "Monitor storage");
static_assert(alignof(XG::Monitor) == alignof(CRITICAL_SECTION), "Monitor alignment");

namespace XG {

Monitor::Monitor(unsigned int spin_count) {
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_data), spin_count);
}

Monitor::~Monitor() { DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_data)); }

void Monitor::Lock() { EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_data)); }

int Monitor::TryLock() { return TryEnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_data)); }

void Monitor::Unlock() { LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_data)); }

}  // namespace XG
