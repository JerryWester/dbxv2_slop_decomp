#pragma once
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Chat {
class ScrollContext;
class LogScrollView;
struct LoggerLayoutChecks;

// Non-owning 0x92-byte projection copied by existing callers. Logger stores it
// at +0x14 in a 0xa8-byte entry; the projection's internal fields stay opaque.
struct LoggerRecordView {
    unsigned char bytes[0x92];
};
static_assert(sizeof(LoggerRecordView) == 0x92, "owned fixed copy extent");

// C666 allocation. Shared folded getters and other class helpers stay external.
class Logger {
public:
    Logger();
    Logger(const Logger& other);
    virtual ~Logger();
    void sub_1402a4480();
    unsigned int sub_1402a44e0() const;
    unsigned int sub_1402a4550() const;
    int sub_1402a46d0(int index) const;
    const wchar_t* sub_1402a4590(int index) const;
    const wchar_t* sub_1402a4560(int index) const;
    unsigned char* sub_1402a44f0(unsigned char* color, int index) const;
    const LoggerRecordView* sub_1402a45c0(int index) const;
private:
    struct Entry {
        unsigned int first_offset;
        unsigned int second_offset;
        unsigned int color;
        unsigned int unknown0c;
        unsigned int unknown10;
        LoggerRecordView record;
    };
    inline void ClearBuffers();
    inline const Entry& GetEntry(int index) const;
    unsigned int m_text_units;       // +0x08, allocated UTF16 extent
    unsigned int m_entry_capacity;   // +0x0c
    wchar_t* m_text;                 // +0x10
    unsigned int m_unknown18;
    unsigned int m_unknown1c;
    Entry* m_entries;                // +0x20
    unsigned int m_head;             // +0x28, cyclic entry offset
    unsigned int m_unknown2c;
    unsigned int m_unknown30;
    ScrollContext* m_context;  // +0x38; accessed through the owned parent at +0x40
    friend class LogScrollView;
    friend struct LoggerLayoutChecks;
};
struct LoggerLayoutChecks {
    static_assert(sizeof(Logger::Entry) == 0xa8, "owned entry allocation stride");
    static_assert(offsetof(Logger::Entry, record) == 0x14, "owned record projection");
    static_assert(offsetof(Logger, m_text_units) == 0x08, "owned UTF16 extent");
    static_assert(offsetof(Logger, m_entry_capacity) == 0x0c, "owned entry extent");
    static_assert(offsetof(Logger, m_text) == 0x10, "owned text arena");
    static_assert(offsetof(Logger, m_unknown18) == 0x18, "owned scalar");
    static_assert(offsetof(Logger, m_entries) == 0x20, "owned entry arena");
    static_assert(offsetof(Logger, m_head) == 0x28, "owned ring head");
    static_assert(offsetof(Logger, m_unknown30) == 0x30, "owned scalar");
    static_assert(offsetof(Logger, m_context) == 0x38, "existing caller context");
};
static_assert(sizeof(Logger) == 0x40, "C666 embedded Logger extent");
static_assert(alignof(Logger) == 8, "C666 member alignment");
}}}}
