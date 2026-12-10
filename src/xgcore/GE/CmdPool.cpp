#include "GE/CmdPool.h"
#include "XG/Heap.h"
#include <windows.h>

namespace XG {
namespace GE {

struct CmdPoolMemory {
    unsigned char* base;
    unsigned __int64 size;
    unsigned char unk10[0x18];
    void* owner;
};

struct CmdPoolAllocator {
    CmdPoolMemory* Alloc(unsigned __int64 size, unsigned __int64 align, int flags);  // sub_1800e9e50
};

extern CmdPoolAllocator* g_cmd_pool_allocator;  // dat_1805d2d80

namespace {

class ScopedCS {
public:
    explicit ScopedCS(CRITICAL_SECTION& cs) : m_cs(&cs) {
        EnterCriticalSection(m_cs);
    }
    ~ScopedCS() {
        LeaveCriticalSection(m_cs);
    }

private:
    CRITICAL_SECTION* m_cs;
};

}  // namespace

static_assert(sizeof(TagSegment) == 0x18, "TagSegment size");
static_assert(sizeof(CmdSegment) == 0x10, "CmdSegment size");
static_assert(sizeof(CmdPool) == 0x68, "CmdPool size");

CmdPool::CmdPool()
    : m_tag_segments(),
      m_memory(nullptr),
      m_buffer_count(0),
      m_buffer_index(0),
      m_segments_per_buffer(0),
      m_used_segments(0) {
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_cs), 0);
}

CmdPool::~CmdPool() {
    DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_cs));
}

ErrorCode CmdPool::Initialize(unsigned __int64 buffer_size, unsigned __int64 buffer_count) {
    if (buffer_size < 0x10000) {
        return kErrorCode_InvalidArg;
    }
    if (buffer_count < 1) {
        return kErrorCode_InvalidArg;
    }
    unsigned __int64 aligned = (buffer_size + 0xffff) & ~0xffffull;
    m_buffer_count = buffer_count;
    m_segments_per_buffer = aligned >> 16;
    m_buffer_index = 0;
    m_used_segments = 0;
    unsigned __int64 total = aligned * buffer_count;
    m_memory = g_cmd_pool_allocator ? g_cmd_pool_allocator->Alloc(total, 0x10000, 1) : nullptr;
    if (!m_memory) {
        return kErrorCode_Failed;
    }
    return kErrorCode_Success;
}

void CmdPool::GetStats(Stats& stats) const {
    stats.tag_segment_count = m_tag_segments.size();
    stats.segments_per_buffer = m_segments_per_buffer;
    stats.used_segments = m_used_segments;
}

void CmdPool::AllocCmdSegment(CmdSegment& seg, unsigned __int64 qwords) {
    unsigned __int64 count = 1;
    if (qwords != 0) {
        count = (qwords + 0x1fff) >> 13;
    }
    ScopedCS lock(*reinterpret_cast<CRITICAL_SECTION*>(m_cs));
    unsigned __int64 addr = reinterpret_cast<unsigned __int64>(m_memory->base) +
                            ((m_segments_per_buffer * m_buffer_index + m_used_segments) << 16);
    seg.begin = reinterpret_cast<void*>(addr);
    seg.end = reinterpret_cast<void*>(addr + (count << 16));
    m_used_segments += count;
}

}  // namespace GE
}  // namespace XG
