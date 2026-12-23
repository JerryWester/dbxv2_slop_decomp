#include "GE/CmdPool.h"
#include "GE/Heap.h"
#include "GE/StaticCmdUnit.h"
#include "XG/Heap.h"
#include <windows.h>
#include <cstring>
#include <memory>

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

// GUESS: names of the sort functions.
// Merges the sorted runs [begin, middle) and [middle, last] through work.
void MergeTagRuns(CmdTag* tags, CmdTag* work, unsigned __int64 begin, unsigned __int64 middle, unsigned __int64 last) {
    unsigned __int64 left_last = middle - 1;
    unsigned __int64 count = last - begin + 1;
    unsigned __int64 out = begin;
    while (begin <= left_last && middle <= last) {
        if (tags[begin].priority <= tags[middle].priority)
            work[out++] = tags[begin++];
        else
            work[out++] = tags[middle++];
    }
    unsigned __int64 rest = left_last - begin + 1;
    std::memcpy(&work[out], &tags[begin], rest * sizeof(CmdTag));
    out += rest;
    std::memcpy(&work[out], &tags[middle], (last - middle + 1) * sizeof(CmdTag));
    unsigned __int64 first = last - count + 1;
    std::memcpy(&tags[first], &work[first], count * sizeof(CmdTag));
}

void SortTagRange(CmdTag* tags, CmdTag* work, unsigned __int64 begin, unsigned __int64 last) {
    if (last > begin) {
        unsigned __int64 middle = (begin + last) / 2;
        SortTagRange(tags, work, begin, middle);
        SortTagRange(tags, work, middle + 1, last);
        MergeTagRuns(tags, work, begin, middle + 1, last);
    }
}

// Merges two sorted arrays into out.
void MergeTagArrays(CmdTag* out, const CmdTag* a, unsigned __int64 a_count, const CmdTag* b, unsigned __int64 b_count) {
    unsigned __int64 i = 0;
    unsigned __int64 j = 0;
    unsigned __int64 n = 0;
    while (i < a_count && j < b_count) {
        if (a[i].priority <= b[j].priority)
            out[n++] = a[i++];
        else
            out[n++] = b[j++];
    }
    while (i < a_count) out[n++] = a[i++];
    while (j < b_count) out[n++] = b[j++];
}

static_assert(sizeof(TagSegment) == 0x18, "TagSegment size");
static_assert(sizeof(CmdSegment) == 0x10, "CmdSegment size");
static_assert(sizeof(CmdPool) == 0x68, "CmdPool size");

CmdPool::CmdPool()
    : m_tag_segments(),
      m_memory(nullptr),
      m_buffer_count(0),
      m_buffer_index(0),
      m_segments_per_buffer(0),
      m_used_segments(0) {}

CmdPool::~CmdPool() {}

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
    m_memory = Malloc(0x10000, total, kHeapSeek_High, nullptr, -1);
    if (!m_memory) {
        return kErrorCode_Failed;
    }
    return kErrorCode_Success;
}

void CmdPool::Finalize() {
    for (std::list<TagSegment>::iterator it = m_tag_segments.begin(); it != m_tag_segments.end(); ++it) delete[] it->begin;
    m_tag_segments.clear();
    if (m_memory) Free(m_memory);
    m_memory = nullptr;
}

void CmdPool::GetStats(Stats& stats) const {
    stats.tag_segment_count = m_tag_segments.size();
    stats.segments_per_buffer = m_segments_per_buffer;
    stats.used_segments = m_used_segments;
}

TagSegment* CmdPool::CreateTagSegment() {
    ScopedCS lock(m_monitor);
    TagSegment* result = nullptr;
    CmdTag* tags = XG_NEW_ALIGNED(16) CmdTag[128];
    if (tags) {
        TagSegment segment;
        segment.begin = tags;
        segment.end = tags + 128;
        segment.count = 0;
        m_tag_segments.push_back(segment);
        result = &m_tag_segments.back();
    }
    return result;
}

void CmdPool::AllocCmdSegment(CmdSegment& seg, unsigned __int64 qwords) {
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

// Sorts the tags of all segments by priority into unit, gives the segments
// back and goes on to the next command buffer.
void CmdPool::MergeTag(StaticCmdUnit& unit) {
    if (m_tag_segments.empty()) return;
    unsigned __int64 total = 0;
    for (std::list<TagSegment>::iterator it = m_tag_segments.begin(); it != m_tag_segments.end(); ++it) total += it->count;
    unit.Create(0, total);
    for (std::list<TagSegment>::iterator it = m_tag_segments.begin(); it != m_tag_segments.end(); ++it) {
        if (it->count > 1) {
            std::unique_ptr<CmdTag[]> work(XG_NEW_ALIGNED(16) CmdTag[it->count]);
            SortTagRange(it->begin, work.get(), 0, it->count - 1);
        }
    }
    while (m_tag_segments.size() > 1) {
        TagSegment last = m_tag_segments.back();
        m_tag_segments.pop_back();
        TagSegment& segment = m_tag_segments.back();
        CmdTag* tags = XG_NEW_ALIGNED(16) CmdTag[segment.count + last.count];
        if (!tags) return;
        MergeTagArrays(tags, segment.begin, segment.count, last.begin, last.count);
        delete[] segment.begin;
        delete[] last.begin;
        segment.begin = tags;
        segment.count += last.count;
    }
    TagSegment& segment = m_tag_segments.front();
    unit.CopyTag(segment.begin, segment.count);
    delete[] segment.begin;
    m_tag_segments.clear();
    m_used_segments = 0;
    m_buffer_index = (m_buffer_index + 1) % m_buffer_count;
}

}  // namespace GE
}  // namespace XG
