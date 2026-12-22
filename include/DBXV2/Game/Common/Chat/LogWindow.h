#pragma once
#include <cstddef>

namespace XG { namespace Game { namespace Common { namespace Chat {
struct LogWindowLayoutChecks;
// C666 allocation; provider internals and the complete API remain external.
class LogWindow {
public:
    LogWindow();
    virtual ~LogWindow();
    void sub_1402a5560();
    void sub_1402a2680(void* context);
    void sub_1402a5670(void* context, int value, void* extra, int last_value);
    void sub_1402a5750();
    void sub_1402a5620();
    void sub_1402a55c0();
    int sub_1402a5610();
    int sub_1402a55b0();
private:
    inline void Clear();
protected:
    void* m_handle;                   // +0x08, borrowed provider object
private:
    unsigned __int64 m_open_id;       // +0x10, opaque identifier
    unsigned __int64 m_close_id;      // +0x18, opaque identifier
    int m_window_state;               // +0x20: 0 closed, 1 opening, 2 open, 3 closing
    friend struct LogWindowLayoutChecks;
};
struct LogWindowLayoutChecks {
    static_assert(offsetof(LogWindow, m_handle) == 0x08, "owned handle");
    static_assert(offsetof(LogWindow, m_open_id) == 0x10, "owned open identifier");
    static_assert(offsetof(LogWindow, m_close_id) == 0x18, "owned close identifier");
    static_assert(offsetof(LogWindow, m_window_state) == 0x20, "owned window state");
};
static_assert(sizeof(LogWindow) == 0x28, "C666 embedded LogWindow extent");
static_assert(alignof(LogWindow) == 8, "C666 member alignment");
}}}}
