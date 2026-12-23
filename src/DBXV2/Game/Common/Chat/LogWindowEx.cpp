#include "XG/Heap.h"
#include "Game/Common/Chat/LogWindowEx.h"
#include "Game/Common/Message/File.h"

// Real SDK declarations only, as in NonRealTimeObserver/CSZenyWindow.
namespace std {
extern template void basic_string<wchar_t>::_Tidy_deallocate();
extern template basic_string<wchar_t>& basic_string<wchar_t>::append(const wchar_t*);
}

namespace {
// A slot-38 argument has a 16-byte header and a 16-byte payload.
// Only the observed tag, integer, double and UTF16 pointer/length fields are used.
struct WindowValueABI {
    unsigned int type;
    unsigned int unknown04;
    unsigned __int64 unknown08;
    union {
        int integer;
        double number;
        struct {
            const wchar_t* data;
            unsigned int length;
            unsigned int unknown1c;
        } text;
    } payload;
};
static_assert(sizeof(WindowValueABI) == 0x20, "owned tagged stride");
static_assert(offsetof(WindowValueABI, payload) == 0x10, "owned payload");
static_assert(offsetof(WindowValueABI, payload.text.length) == 0x18, "owned length");
// GUESS: interface of the provider's window, as in LogWindow.cpp. Only the slots
// used here have a signature.
class WindowObject {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual unsigned __int64 vf36(const void* name) = 0;
    virtual void vf37() = 0;
    virtual void vf38(unsigned __int64 id, WindowValueABI* result, int count, const WindowValueABI* arguments) = 0;
};
inline void SetTextValue(WindowValueABI& value, const std::wstring& text) {
    value.type = 6;
    value.payload.text.data = text.c_str();
    value.payload.text.length = static_cast<unsigned int>(std::char_traits<wchar_t>::length(text.c_str()));
}
}

extern "C" int sub_1402b9cf0();
extern "C" void* sub_140698980();
extern "C" void sub_140698b90(void* service, void* handle, int* marker);

namespace XG { namespace Game { namespace Common { namespace Chat {
// Original contents stay unread; lookup identifiers have only address identity.
extern const unsigned char dat_140f9f140[];
extern const unsigned char dat_140f9f158[];
extern const unsigned char dat_140f9f170[];
extern const unsigned char dat_140f9f180[];
extern const unsigned char dat_140f9ed48[];
extern const unsigned char dat_140f9f190[];
extern const unsigned char dat_140f9f1a0[];
extern const unsigned char dat_140f9f1b0[];
extern const wchar_t dat_140f9edd0[];
extern const wchar_t dat_140f9f1c0[];
extern const wchar_t dat_140f9f1e0[];
extern const wchar_t dat_140f9f200[];
extern const wchar_t dat_140f9f220[];

LogWindowEx::LogWindowEx() : m_marker(-1) {
    m_handle = nullptr;
    m_message_data = nullptr;
    sub_1402a5910();
}

inline LogWindowEx::~LogWindowEx() {
    sub_1402a5910();
}

void LogWindowEx::sub_1402a5900(void* context) {
    sub_1402a2680(context);
}

void LogWindowEx::sub_1402a5910() {
    sub_1402a5560();
    m_positive_id = 0;
    m_negative_id = 0;
    m_mode_text_id = 0;
    m_numeric_id = 0;
    m_unknown48 = 0;
    m_payload_id = 0;
    m_value_id = 0;
    m_mode = 0;
    m_mode_text.clear();
    m_text90.clear();
    m_value = 0;
    m_cached_config = 0;
}

void LogWindowEx::sub_1402a5980(void* context, int value, void* extra,
                              int last_value, void* more) {
    sub_1402a5670(context, value, extra, last_value);
    m_positive_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f140);
    m_negative_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f158);
    m_mode_text_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f170);
    m_unknown48 = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f180);
    m_numeric_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9ed48);
    m_payload_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f190);
    m_value_id = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f1a0);
    m_unknown68 = static_cast<WindowObject*>(m_handle)->vf36(dat_140f9f1b0);
    m_value = 0;
    m_message_data = static_cast<const Message::MsgData*>(more);
    sub_1402a5fe0(0);
    sub_1402a5cb0(0);
    m_cached_config = sub_1402b9cf0();
    WindowValueABI argument;
    argument.type = 3;
    argument.payload.integer = m_value;
    static_cast<WindowObject*>(m_handle)->vf38(m_value_id, nullptr, 1, &argument);
}

void LogWindowEx::sub_1402a5ad0(int value) {
    if (m_handle) {
        sub_1402a5cb0(value);
        m_value = value;
        WindowValueABI argument;
        argument.type = 3;
        argument.payload.integer = value;
        static_cast<WindowObject*>(m_handle)->vf38(m_value_id, nullptr, 1, &argument);
    }
}

void LogWindowEx::sub_1402a5b30(const void* first, const void* second) {
    if (m_handle && first && second) {
        auto* first_text = static_cast<const wchar_t*>(first);
        auto* second_text = static_cast<const wchar_t*>(second);
        m_first_payload = first_text;
        WindowValueABI arguments[3];
        SetTextValue(arguments[0], m_first_payload);
        m_combined_payload = first_text;
        m_combined_payload.append(dat_140f9edd0);
        m_combined_payload.append(second_text);
        SetTextValue(arguments[1], m_combined_payload);
        arguments[2].type = 3;
        arguments[2].payload.integer = m_cached_config;
        static_cast<WindowObject*>(m_handle)->vf38(m_payload_id, nullptr, 3, arguments);
    }
}

void LogWindowEx::sub_1402a5f30(int first, int second, int context_value) {
    if (m_handle) {
        WindowValueABI arguments[3];
        arguments[0].type = 4;
        arguments[0].payload.number = static_cast<double>(first);
        arguments[1].type = 4;
        arguments[1].payload.number = static_cast<double>(second);
        arguments[2].type = 4;
        arguments[2].payload.number = static_cast<double>(context_value);
        static_cast<WindowObject*>(m_handle)->vf38(m_numeric_id, nullptr, 3, arguments);
    }
}

int LogWindowEx::sub_1402a5fe0(int direction) {
    if (!m_handle) return 0xff;
    m_mode += direction;
    if (m_mode < 0) m_mode = 3;
    else if (m_mode > 3) m_mode = 0;
    if (direction < 0) {
        static_cast<WindowObject*>(m_handle)->vf38(m_negative_id, nullptr, 0, nullptr);
    } else if (direction > 0) {
        static_cast<WindowObject*>(m_handle)->vf38(m_positive_id, nullptr, 0, nullptr);
    }
    struct {
        int modes[4];
        const wchar_t* labels[4];
    } table;
    if (!m_message_data) table.labels[0] = nullptr;
    else table.labels[0] = Message::MsgData::ResolveTextW(m_message_data, dat_140f9f1c0, 0);
    if (!m_message_data) table.labels[1] = nullptr;
    else table.labels[1] = Message::MsgData::ResolveTextW(m_message_data, dat_140f9f1e0, 0);
    if (!m_message_data) table.labels[2] = nullptr;
    else table.labels[2] = Message::MsgData::ResolveTextW(m_message_data, dat_140f9f200, 0);
    table.labels[3] = m_message_data ? Message::MsgData::ResolveTextW(m_message_data, dat_140f9f220, 0) : nullptr;
    table.modes[0] = 0xff;
    table.modes[1] = 8;
    table.modes[2] = 2;
    table.modes[3] = 4;
    m_mode_text = table.labels[m_mode];
    WindowValueABI argument;
    SetTextValue(argument, m_mode_text);
    static_cast<WindowObject*>(m_handle)->vf38(m_mode_text_id, nullptr, 1, &argument);
    return table.modes[m_mode];
}

void LogWindowEx::sub_1402a6200() {
    sub_1402a5750();
    void* handle = m_handle;
    if (handle) sub_140698b90(sub_140698980(), handle, &m_marker);
}

}}}}
