#include "GE/StaticCmdUnit.h"
#include "XG/Heap.h"
#include <cstring>

namespace XG {
namespace GE {

static_assert(sizeof(CmdTag) == 0x10, "CmdTag size");
static_assert(sizeof(CommandContext) == 0x20, "CommandContext size");
static_assert(sizeof(StaticCmdUnit) == 0x40, "StaticCmdUnit size");

StaticCmdUnit::StaticCmdUnit()
    : m_stats(), m_cmd_buf(nullptr), m_tag_buf(nullptr), m_cmd_cur(nullptr), m_tag_cur(nullptr) {}

StaticCmdUnit::~StaticCmdUnit() {}

ErrorCode StaticCmdUnit::Create(unsigned __int64 cmd_qwords, unsigned __int64 tag_count) {
    if (cmd_qwords) {
        m_cmd_buf = static_cast<unsigned long long*>(
            XG::g_heap.Alloc(cmd_qwords * sizeof(unsigned long long), 0x1000, nullptr, -1, nullptr));
        if (!m_cmd_buf) {
            return kErrorCode_Failed;
        }
    }
    if (tag_count) {
        m_tag_buf = static_cast<CmdTag*>(
            XG::g_heap.Alloc(tag_count * sizeof(CmdTag), 0x1000, nullptr, -1, nullptr));
        if (!m_tag_buf) {
            return kErrorCode_Failed;
        }
    }
    Reset();
    return kErrorCode_Success;
}

void StaticCmdUnit::Release() {
    if (m_cmd_buf) {
        XG::g_heap.Free(m_cmd_buf);
        m_cmd_buf = nullptr;
    }
    if (m_tag_buf) {
        XG::g_heap.Free(m_tag_buf);
        m_tag_buf = nullptr;
    }
}

void StaticCmdUnit::Reset() {
    m_cmd_cur = m_cmd_buf;
    m_tag_cur = m_tag_buf;
    m_stats.cmd_qwords = 0;
    m_stats.buf_qwords = 0;
    m_stats.tag_count = 0;
}

const CmdUnit::Stats& StaticCmdUnit::GetStats() const {
    return m_stats;
}

void StaticCmdUnit::GetContext(CommandContext& ctx) const {
    if (m_tag_buf) {
        ctx.tag_begin = m_tag_buf;
        ctx.tag_end = m_tag_cur;
        ctx.unk10 = nullptr;
        ctx.unk18 = nullptr;
    } else {
        ctx.tag_begin = nullptr;
        ctx.tag_end = nullptr;
        ctx.unk10 = nullptr;
        ctx.unk18 = nullptr;
    }
}

void StaticCmdUnit::AddNewTag(unsigned int priority) {
    CmdTag* tag = m_tag_cur;
    tag->cmd = m_cmd_cur;
    tag->priority = priority;
    ++m_tag_cur;
}

void StaticCmdUnit::CopyTag(const CmdTag* tags, unsigned __int64 count) {
    std::memcpy(m_tag_cur, tags, count * sizeof(CmdTag));
    m_tag_cur += count;
}

unsigned long long* StaticCmdUnit::ReserveCommand(unsigned __int64 qwords, unsigned __int64) {
    unsigned long long* ptr = m_cmd_cur;
    m_cmd_cur += qwords;
    m_stats.cmd_qwords += qwords;
    return ptr;
}

unsigned long long* StaticCmdUnit::ReserveBuffer(unsigned __int64 size, unsigned __int64 align) {
    unsigned long long* header = m_cmd_cur;
    unsigned long long* after_header = header + 1;
    unsigned long long* aligned = reinterpret_cast<unsigned long long*>(
        (reinterpret_cast<unsigned __int64>(after_header) + (align - 1)) & ~(align - 1));
    unsigned __int64 pad_qwords = static_cast<unsigned __int64>(aligned - after_header);
    unsigned __int64 data_qwords = (size + 7) >> 3;
    unsigned __int64 total_qwords = data_qwords + pad_qwords;
    *header = total_qwords + 1;
    m_cmd_cur += total_qwords + 1;
    m_stats.cmd_qwords += pad_qwords + 1;
    m_stats.buf_qwords += data_qwords;
    return after_header + pad_qwords;
}

}  // namespace GE
}  // namespace XG
