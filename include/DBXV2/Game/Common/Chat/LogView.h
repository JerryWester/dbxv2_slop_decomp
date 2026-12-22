#pragma once
#include "Game/Common/Chat/LogOggy.h"
#include "Game/Common/Chat/Logger.h"
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Chat {
struct LogViewLayoutChecks;
// C666 allocation; borrowed provider implementations and complete APIs stay external.
class LogView {
public:
    LogView();
    virtual ~LogView();
    void sub_1402a27b0();
    void sub_1402a2710(void* context);
    void sub_1402a2ad0(void* context, int value, void* extra);
    void sub_1402a3790(float transition);
private:
    LogOggy m_log_oggy;          // +0x08, extent0x50
    Logger* m_logger;           // +0x58, borrowed
    unsigned int m_capacity;    // +0x60
    unsigned int m_revision;    // +0x64
    friend struct LogViewLayoutChecks;
    static_assert(offsetof(LogOggy, m_handle) == 0x08, "owned handle");
    static_assert(offsetof(LogOggy, m_unknown10) == 0x10, "owned identifier");
    static_assert(offsetof(LogOggy, m_unknown28) == 0x28, "owned identifier");
    static_assert(offsetof(LogOggy, m_unknown30) == 0x30, "owned identifier");
    static_assert(offsetof(LogOggy, m_unknown40) == 0x40, "owned identifier");
    static_assert(offsetof(LogOggy, m_unknown48) == 0x48, "owned identifier");
};
struct LogViewLayoutChecks {
    static_assert(offsetof(LogView, m_log_oggy) == 0x08, "owned member");
    static_assert(offsetof(LogView, m_logger) == 0x58, "owned borrowed logger");
    static_assert(offsetof(LogView, m_capacity) == 0x60, "owned capacity");
    static_assert(offsetof(LogView, m_revision) == 0x64, "owned revision");
};
static_assert(sizeof(LogView) == 0x68, "C666 embedded LogView extent");
static_assert(alignof(LogView) == 8, "C666 member alignment");
}}}}
