#pragma once
// The constructor and the destructor of XG::Monitor, for xgcore only. The DLL
// exports them (0x1800d68f0, 0x1800bb7f0) and expands them in the constructors
// of Log::Manager (0x1800d414c) and CmdPool (0x1800e47b7) and in ~CmdPool
// (0x1800e4830).
#include "XG/Monitor.h"
#include <windows.h>

namespace XG {

inline Monitor::Monitor(unsigned int spin_count) {
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_data), spin_count);
}

inline Monitor::~Monitor() { DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_data)); }

}  // namespace XG
