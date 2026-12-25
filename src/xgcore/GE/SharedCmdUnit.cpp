#ifndef XG_GE_CMDUNIT_EXPORT_NAMES
#define XG_GE_CMDUNIT_EXPORT_NAMES
#endif
#include "GE/ReleaseImpl.h"
#include "GE/CmdPoolImpl.h"
#include "GE/StaticCmdUnit.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

// Not in an unnamed namespace: its number in the symbol names depends on the
// path of the checkout.
class SharedCmdUnitImpl : public CmdUnit {
public:
    SharedCmdUnitImpl() : m_stats(), m_pool(CmdPool::GetInstancePtr()), m_tags(nullptr), m_cursor(nullptr), m_end(nullptr) {}
    virtual ~SharedCmdUnitImpl() {}
    virtual void Reset() override;
    virtual const Stats& GetStats() const override;
    virtual void AddNewTag(unsigned int priority) override;
    virtual unsigned long long* ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) override;
    virtual unsigned long long* ReserveBuffer(unsigned __int64 size, unsigned __int64 align) override;

private:
    void NewSegment(unsigned __int64 qwords);  // GUESS name

    Stats m_stats;
    CmdPool* m_pool;
    TagSegment* m_tags;            // 0x28
    unsigned long long* m_cursor;  // 0x30
    unsigned long long* m_end;     // 0x38
};

static_assert(sizeof(SharedCmdUnitImpl) == 0x40, "SharedCmdUnitImpl size");

// The id of the command that goes on at the address behind it.
const unsigned long long kJump = 0x02ull << 16;

inline unsigned __int64 paddingOf(const unsigned long long* cursor, unsigned __int64 align) {
    const unsigned long long* aligned =
        reinterpret_cast<const unsigned long long*>((reinterpret_cast<uintptr_t>(cursor) + (align - 1)) & ~(align - 1));
    return aligned - cursor;
}

void SharedCmdUnitImpl::AddNewTag(unsigned int priority) {
    if (!m_tags || m_tags->begin + m_tags->count >= m_tags->end) {
        m_tags = m_pool->CreateTagSegment();
        if (!m_tags) return;
        if (!m_cursor) NewSegment(0);
    }
    TagSegment* tags = m_tags;
    unsigned int index = tags->count++;
    CmdTag* tag = tags->begin + index;
    if (tag) {
        tag->priority = priority;
        tag->cmd = m_cursor;
        ++m_stats.tag_count;
    }
}

unsigned long long* SharedCmdUnitImpl::ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) {
    unsigned long long* cmd = m_cursor;
    if (cmd + ((align >> 3) - 1 + qwords) >= m_end) {
        NewSegment(qwords);
        cmd[0] = kJump;
        cmd[1] = reinterpret_cast<unsigned long long>(m_cursor);
    } else {
        unsigned __int64 padding = paddingOf(cmd, align);
        cmd[0] = padding;
        m_cursor += padding;
    }
    unsigned long long* result = m_cursor;
    m_cursor = result + qwords;
    m_stats.cmd_qwords += qwords + 2;
    return result;
}

unsigned long long* SharedCmdUnitImpl::ReserveBuffer(unsigned __int64 size, unsigned __int64 align) {
    unsigned long long* cmd = m_cursor;
    unsigned __int64 qwords = (size + 7) >> 3;
    if (cmd + ((align >> 3) + qwords) >= m_end) {
        NewSegment(qwords);
        cmd[0] = kJump;
        cmd[1] = reinterpret_cast<unsigned long long>(m_cursor + qwords);
    } else {
        m_cursor = cmd + 1;
        unsigned __int64 padding = paddingOf(m_cursor, align);
        cmd[0] = padding + (qwords + 1);
        m_cursor += padding;
    }
    unsigned long long* result = m_cursor;
    m_stats.cmd_qwords += 2;
    m_stats.buf_qwords += qwords;
    m_cursor = result + qwords;
    return result;
}

void SharedCmdUnitImpl::NewSegment(unsigned __int64 qwords) {
    CmdSegment segment;
    m_pool->AllocCmdSegment(segment, qwords + 2);
    m_cursor = static_cast<unsigned long long*>(segment.begin);
    m_end = static_cast<unsigned long long*>(segment.end) - 2;  // leaves room for a jump
}

static_assert(sizeof(SharedCmdUnit) == 0x10, "SharedCmdUnit size");

SharedCmdUnit::SharedCmdUnit() {
    m_unit = nullptr;
}

SharedCmdUnit::~SharedCmdUnit() {
    delete m_unit;
}

ErrorCode SharedCmdUnit::Create() {
    CmdUnit* unit = XG_NEW_ALIGNED(16) SharedCmdUnitImpl();
    delete m_unit;
    m_unit = unit;
    return unit ? kErrorCode_Success : kErrorCode_Failed;
}

void SharedCmdUnit::Reset() {
    m_unit->Reset();
}

const CmdUnit::Stats& SharedCmdUnit::GetStats() const {
    return m_unit->GetStats();
}

void SharedCmdUnit::AddNewTag(unsigned int priority) {
    m_unit->AddNewTag(priority);
}

unsigned long long* SharedCmdUnit::ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) {
    return m_unit->ReserveCommand(qwords, align);
}

unsigned long long* SharedCmdUnit::ReserveBuffer(unsigned __int64 size, unsigned __int64 align) {
    return m_unit->ReserveBuffer(size, align);
}

}  // namespace GE
}  // namespace XG
