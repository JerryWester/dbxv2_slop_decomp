#pragma once
// Expanded by the game in SharedCmdUnitImpl::NewSegment (0x1800e5300), for
// xgcore only. The DLL still exports it.
#include "GE/CmdPool.h"
#include "GE/Heap.h"
#include <windows.h>

namespace XG {
namespace GE {

namespace {

// A MonitorLock with the calls of Monitor that link-time code generation inlined.
class ScopedCS {
public:
    explicit ScopedCS(Monitor& monitor) : m_cs(reinterpret_cast<CRITICAL_SECTION*>(&monitor)) {
        EnterCriticalSection(m_cs);
    }
    ~ScopedCS() {
        LeaveCriticalSection(m_cs);
    }

private:
    CRITICAL_SECTION* m_cs;
};

}  // namespace

// Reserves whole command segments of 0x10000 bytes in the current buffer.
inline void CmdPool::AllocCmdSegment(CmdSegment& seg, unsigned __int64 qwords) {
    unsigned __int64 count = 1;
    if (qwords != 0) {
        count = (qwords + 0x1fff) >> 13;
    }
    ScopedCS lock(m_monitor);
    unsigned __int64 addr = m_memory->m_address +
                            ((m_segments_per_buffer * m_buffer_index + m_used_segments) << 16);
    seg.begin = reinterpret_cast<void*>(addr);
    seg.end = reinterpret_cast<void*>(addr + (count << 16));
    m_used_segments += count;
}

}  // namespace GE
}  // namespace XG
