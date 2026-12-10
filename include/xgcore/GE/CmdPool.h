#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/Singleton.h"
#include <list>

namespace XG {
namespace GE {

struct TagSegment {
    void* begin;
    void* end;
    unsigned int count;
};

struct CmdSegment {
    void* begin;
    void* end;
};

class StaticCmdUnit;
struct CmdPoolMemory;

class XGCORE_API CmdPool : public Singleton<CmdPool> {
public:
    struct Stats {
        unsigned __int64 tag_segment_count;
        unsigned __int64 segments_per_buffer;
        unsigned __int64 used_segments;
    };

    CmdPool();
    virtual ~CmdPool();

    ErrorCode Initialize(unsigned __int64 buffer_size, unsigned __int64 buffer_count);
    void Finalize();
    void GetStats(Stats& stats) const;
    TagSegment* CreateTagSegment();
    void AllocCmdSegment(CmdSegment& seg, unsigned __int64 qwords);
    void MergeTag(StaticCmdUnit& unit);

private:
    alignas(8) unsigned char m_cs[0x28];    // +0x08  CRITICAL_SECTION
    std::list<TagSegment> m_tag_segments;   // +0x30
    CmdPoolMemory* m_memory;                // +0x40
    unsigned __int64 m_buffer_count;        // +0x48
    unsigned __int64 m_buffer_index;        // +0x50
    unsigned __int64 m_segments_per_buffer; // +0x58
    unsigned __int64 m_used_segments;       // +0x60
};

}  // namespace GE
}  // namespace XG
