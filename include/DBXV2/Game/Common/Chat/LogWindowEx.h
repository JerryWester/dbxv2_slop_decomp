#pragma once
#include "Game/Common/Chat/LogWindow.h"
#include <string>

namespace XG { namespace Game { namespace Common { namespace Message {
struct MsgData;
}}}}

namespace XG { namespace Game { namespace Common { namespace Chat {
struct LogWindowExLayoutChecks;
// C666: public LogWindow base at zero, virtual destructor, size 0x108.
// Other class helpers and complete provider APIs remain external.
class LogWindowEx : public LogWindow {
public:
    LogWindowEx();
    ~LogWindowEx() override;
    void sub_1402a5900(void* context);
    void sub_1402a5910();
    void sub_1402a5980(void* context, int value, void* extra, int last_value,
                      void* more);
    void sub_1402a5f30(int first, int second, int context_value);
    void sub_1402a6200();
    void sub_1402a5ad0(int value);
    int sub_1402a5fe0(int direction);
    // Existing callers retain opaque pointer declarations; owned loops prove UTF16.
    void sub_1402a5b30(const void* first, const void* second);
    void sub_1402a5cb0(int value);  // external helper, body not in this claim
private:
    unsigned __int64 m_positive_id;       // +0x28
    unsigned __int64 m_negative_id;       // +0x30
    unsigned __int64 m_mode_text_id;      // +0x38
    unsigned __int64 m_numeric_id;        // +0x40
    unsigned __int64 m_unknown48;         // opaque identifier
    unsigned __int64 m_payload_id;        // +0x50
    unsigned __int64 m_value_id;          // +0x58
    int m_marker;                        // +0x60, opaque service output
    unsigned int m_unknown64;
    unsigned __int64 m_unknown68;         // opaque identifier, reset leaves it alone
    std::wstring m_mode_text;            // +0x70
    std::wstring m_text90;
    std::wstring m_first_payload;        // +0xb0
    std::wstring m_combined_payload;     // +0xd0
    int m_value;                         // +0xf0
    int m_cached_config;                 // +0xf4
    int m_mode;                          // +0xf8
    unsigned int m_unknownfc;
    const Message::MsgData* m_message_data;  // +0x100
    friend struct LogWindowExLayoutChecks;
};
struct LogWindowExLayoutChecks {
    static_assert(offsetof(LogWindowEx, m_positive_id) == 0x28, "owned identifier");
    static_assert(offsetof(LogWindowEx, m_marker) == 0x60, "owned service output");
    static_assert(offsetof(LogWindowEx, m_unknown68) == 0x68, "owned identifier");
    static_assert(offsetof(LogWindowEx, m_mode_text) == 0x70, "owned string");
    static_assert(offsetof(LogWindowEx, m_text90) == 0x90, "owned string");
    static_assert(offsetof(LogWindowEx, m_first_payload) == 0xb0, "owned string");
    static_assert(offsetof(LogWindowEx, m_combined_payload) == 0xd0, "owned string");
    static_assert(offsetof(LogWindowEx, m_value) == 0xf0, "owned value");
    static_assert(offsetof(LogWindowEx, m_cached_config) == 0xf4, "owned config");
    static_assert(offsetof(LogWindowEx, m_mode) == 0xf8, "owned mode");
    static_assert(offsetof(LogWindowEx, m_message_data) == 0x100, "owned message table");
};
static_assert(sizeof(LogWindowEx) == 0x108, "C666 LogWindowEx allocation");
static_assert(alignof(LogWindowEx) == 8, "C666 member alignment");
}}}}
