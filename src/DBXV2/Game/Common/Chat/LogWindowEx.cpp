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
struct WindowObjectABI;
struct WindowObjectVTableABI {
    void* unreviewed_slots0_35[36];
    unsigned __int64 (*slot36)(WindowObjectABI*, const void*);
    void* unreviewed_slot37;
    void (*slot38)(WindowObjectABI*, unsigned __int64, WindowValueABI*,
                   int, const WindowValueABI*);
};
struct WindowObjectABI { const WindowObjectVTableABI* table; };
static_assert(offsetof(WindowObjectVTableABI, slot36) == 0x120, "owned lookup slot");
static_assert(offsetof(WindowObjectVTableABI, slot38) == 0x130, "owned invoke slot");
inline void SetTextValue(WindowValueABI& value, const wchar_t* text) {
    value.type = 6;
    value.payload.text.data = text;
    value.payload.text.length = static_cast<unsigned int>(std::char_traits<wchar_t>::length(text));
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
    auto* object = static_cast<WindowObjectABI*>(m_handle);
    m_positive_id = object->table->slot36(object, dat_140f9f140);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_negative_id = object->table->slot36(object, dat_140f9f158);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_mode_text_id = object->table->slot36(object, dat_140f9f170);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_unknown48 = object->table->slot36(object, dat_140f9f180);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_numeric_id = object->table->slot36(object, dat_140f9ed48);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_payload_id = object->table->slot36(object, dat_140f9f190);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_value_id = object->table->slot36(object, dat_140f9f1a0);
    object = static_cast<WindowObjectABI*>(m_handle);
    m_unknown68 = object->table->slot36(object, dat_140f9f1b0);
    m_value = 0;
    m_message_data = static_cast<const Message::MsgData*>(more);
    sub_1402a5fe0(0);
    sub_1402a5cb0(0);
    m_cached_config = sub_1402b9cf0();
    WindowValueABI argument;
    argument.type = 3;
    argument.payload.integer = m_value;
    object = static_cast<WindowObjectABI*>(m_handle);
    object->table->slot38(object, m_value_id, nullptr, 1, &argument);
}

void LogWindowEx::sub_1402a5ad0(int value) {
    if (m_handle) {
        sub_1402a5cb0(value);
        m_value = value;
        WindowValueABI argument;
        argument.type = 3;
        argument.payload.integer = value;
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_value_id, nullptr, 1, &argument);
    }
}

void LogWindowEx::sub_1402a5b30(const void* first, const void* second) {
    if (m_handle && first && second) {
        auto* first_text = static_cast<const wchar_t*>(first);
        auto* second_text = static_cast<const wchar_t*>(second);
        m_first_payload = first_text;
        WindowValueABI arguments[3];
        SetTextValue(arguments[0], m_first_payload.c_str());
        m_combined_payload = first_text;
        m_combined_payload.append(dat_140f9edd0);
        m_combined_payload.append(second_text);
        SetTextValue(arguments[1], m_combined_payload.c_str());
        arguments[2].type = 3;
        arguments[2].payload.integer = m_cached_config;
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_payload_id, nullptr, 3, arguments);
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
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_numeric_id, nullptr, 3, arguments);
    }
}

int LogWindowEx::sub_1402a5fe0(int direction) {
    if (!m_handle) return 0xff;
    m_mode += direction;
    if (m_mode < 0) m_mode = 3;
    else if (m_mode > 3) m_mode = 0;
    if (direction < 0) {
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_negative_id, nullptr, 0, nullptr);
    } else if (direction > 0) {
        auto* object = static_cast<WindowObjectABI*>(m_handle);
        object->table->slot38(object, m_positive_id, nullptr, 0, nullptr);
    }
    const wchar_t* labels[4] = {
        m_message_data ? Message::MsgData::ResolveTextW(m_message_data, dat_140f9f1c0, 0) : nullptr,
        m_message_data ? Message::MsgData::ResolveTextW(m_message_data, dat_140f9f1e0, 0) : nullptr,
        m_message_data ? Message::MsgData::ResolveTextW(m_message_data, dat_140f9f200, 0) : nullptr,
        m_message_data ? Message::MsgData::ResolveTextW(m_message_data, dat_140f9f220, 0) : nullptr
    };
    int modes[4] = {0xff, 8, 2, 4};
    m_mode_text = labels[m_mode];
    WindowValueABI argument;
    SetTextValue(argument, m_mode_text.c_str());
    auto* object = static_cast<WindowObjectABI*>(m_handle);
    object->table->slot38(object, m_mode_text_id, nullptr, 1, &argument);
    return modes[m_mode];
}

void LogWindowEx::sub_1402a6200() {
    sub_1402a5750();
    void* handle = m_handle;
    if (handle) sub_140698b90(sub_140698980(), handle, &m_marker);
}

}}}}
