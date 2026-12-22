#pragma once
#include "Game/Common/Chat/Logger.h"
#include "Game/Common/Chat/LogOggy.h"
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Chat {
class ScrollView;
struct ScrollViewLayoutChecks;
struct LogScrollViewLayoutChecks;

// Caller-only context interface: a direct folded 32-bit getter is observed.
// Its nominal class, fields and allocation extent remain unknown.
class ScrollContext {
public:
    int sub_1400431a0() const;
    int sub_1402a44e0() const;  // C676 folded direct getter, body external
};

// C665/C666 layout; owned methods retain explicit-VA names while APIs are partial.
class LogScrollView {
public:
    LogScrollView();
    virtual ~LogScrollView();
    void sub_1402a2700(void* context);
    void sub_1402a2720();
    void sub_1402a2a70(void* context, int value, ScrollContext* scroll_context,
                      int last_value);
    void sub_1402a3640(int enabled);
    void sub_1402a2d10();
    void sub_1402a2d80(int request, int force);
    // C675 shared folded getter: body stays external and receives no credit.
    // Selection storage used by this class's setter is signed int at +0x9c.
    unsigned int sub_1400ada10() const;
    unsigned int sub_1402a28e0() const;
    void sub_1402a2da0(unsigned int position);
    int sub_1402a2cc0() const;
    const wchar_t* sub_1402a2880() const;
    const wchar_t* sub_1402a2820() const;
    void sub_1402a32c0(int request);  // other class helper, body remains external
private:
    inline int ClampedIndex() const;
    Logger m_logger;             // +0x08
    LogOggy m_log_oggy;           // +0x48
    unsigned int m_line_count;   // +0x98
    int m_selected_index;        // +0x9c
    int m_input_cache;           // +0xa0
    int m_fallback_request;      // +0xa4
    int m_flag_a8;
    friend class ScrollView;
    friend struct ScrollViewLayoutChecks;
    friend struct LogScrollViewLayoutChecks;
    static_assert(offsetof(LogOggy, m_handle) == 0x08, "owned handle access");
    static_assert(offsetof(LogOggy, m_unknown28) == 0x28, "owned identifier");
    static_assert(offsetof(LogOggy, m_unknown30) == 0x30, "owned identifier");
    static_assert(offsetof(LogOggy, m_unknown40) == 0x40, "owned identifier");
};
struct LogScrollViewLayoutChecks {
    static_assert(offsetof(LogScrollView, m_logger) == 0x08, "C666 Logger member");
    static_assert(offsetof(LogScrollView, m_log_oggy) == 0x48, "C666 LogOggy member");
    static_assert(offsetof(LogScrollView, m_line_count) == 0x98, "owned line count");
    static_assert(offsetof(LogScrollView, m_selected_index) == 0x9c, "owned index");
    static_assert(offsetof(LogScrollView, m_input_cache) == 0xa0, "owned cache");
    static_assert(offsetof(LogScrollView, m_fallback_request) == 0xa4, "owned request");
    static_assert(offsetof(LogScrollView, m_flag_a8) == 0xa8, "owned pending request");
};
static_assert(sizeof(LogOggy) == 0x50, "C666 embedded LogOggy extent");
static_assert(sizeof(LogScrollView) == 0xb0, "C666 LogScrollView extent");
static_assert(alignof(LogScrollView) == 8, "C666 member alignment");
}}}}
