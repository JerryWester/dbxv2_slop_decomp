#include "XG/Heap.h"
#include "Game/Common/Chat/LogScrollView.h"
#include "Drv/Drv.h"
#include <algorithm>
#include <string>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace {
// Same non-owning slot-25 contract as the existing LogOggy destructor.
struct OggyManagerABI;
struct OggyManagerVTableABI {
    void* unreviewed_slots[25];
    void (*slot25)(OggyManagerABI*, void*);
};
struct OggyManagerABI { const OggyManagerVTableABI* table; };

// Owned slot-38 calls use a 32-byte tagged value with a double at +0x10.
// Remaining bytes, object internals and all provider bodies stay opaque.
struct OggyValueABI {
    unsigned int type;
    unsigned char unknown04[0x0c];
    double number;
    unsigned char unknown18[8];
};
static_assert(sizeof(OggyValueABI) == 0x20, "owned argument stride");
static_assert(offsetof(OggyValueABI, number) == 0x10, "owned numeric payload");
struct OggyObjectABI;
struct OggyObjectVTableABI {
    void* unreviewed_slot0;
    void (*slot1)(OggyObjectABI*);
    void* unreviewed_slots2_37[36];
    void (*slot38)(OggyObjectABI*, unsigned __int64, OggyValueABI*,
                   int, const OggyValueABI*);
};
struct OggyObjectABI { const OggyObjectVTableABI* table; };
static_assert(offsetof(OggyObjectVTableABI, slot38) == 0x130, "owned invoke slot");
struct InputStateABI {
    unsigned char unknown00[0x6c];
    unsigned int flags6c;
};
}

extern "C" void* sub_140790710();
extern "C" void* g_141568158;  // C676 known assignment context; contents unread
extern "C" int sub_1402f2460(void* context);
extern "C" void* sub_1402eeec0();

namespace XG { namespace Game { namespace Common { namespace Chat {
// Caller contracts only; original data contents and external bodies are unread.
extern int dat_14148d900;
extern const wchar_t dat_140f9eda0[];
extern const wchar_t dat_140f9edb0[];
extern const wchar_t dat_140f86f70[];
extern const wchar_t dat_140f86f8c[];
extern const wchar_t dat_140f9edd0[];
void sub_1401be840(wchar_t* output, std::size_t count, const wchar_t* format, ...);
const wchar_t* sub_1402e5260(const wchar_t* text, int first, int second,
                            int third, int fourth);
void sub_1402a2680(LogOggy* object, void* context);
void sub_1402a2910(LogOggy* object, void* context, int value);
void sub_1402a25b0(LogOggy* object, const wchar_t* text);
class CopiedRecordReceiver {
public:
    // A large by-value argument uses an aligned caller temporary on Windows x64.
    void sub_14077a7e0(LoggerRecordView record);
};
CopiedRecordReceiver* sub_14077a750();

LogScrollView::LogScrollView() {
    m_log_oggy.m_handle = nullptr;
    m_log_oggy.m_unknown10 = 0;
    m_log_oggy.m_unknown18 = 0;
    m_log_oggy.m_unknown20 = 0;
    m_log_oggy.m_unknown28 = 0;
    m_log_oggy.m_unknown30 = 0;
    m_log_oggy.m_unknown38 = 0;
    m_log_oggy.m_unknown40 = 0;
    m_log_oggy.m_unknown48 = 0;
    sub_1402a2720();
}

inline LogScrollView::~LogScrollView() {
    sub_1402a2720();
}

void LogScrollView::sub_1402a2700(void* context) {
    sub_1402a2680(&m_log_oggy, context);
}

void LogScrollView::sub_1402a2720() {
    m_line_count = 0;
    m_selected_index = 0;
    m_input_cache = 0;
    m_fallback_request = 0;
    m_flag_a8 = 0;
    m_logger.m_context = nullptr;
    if (m_log_oggy.m_handle) {
        auto* manager = static_cast<OggyManagerABI*>(sub_140790710());
        manager->table->slot25(manager, m_log_oggy.m_handle);
        m_log_oggy.m_handle = nullptr;
    }
    m_log_oggy.m_unknown10 = 0;
    m_log_oggy.m_unknown18 = 0;
    m_log_oggy.m_unknown20 = 0;
    m_log_oggy.m_unknown28 = 0;
    m_log_oggy.m_unknown30 = 0;
    m_log_oggy.m_unknown38 = 0;
    m_log_oggy.m_unknown40 = 0;
    m_log_oggy.m_unknown48 = 0;
    m_logger.sub_1402a4480();
}

inline int LogScrollView::ClampedIndex() const {
    int last = static_cast<int>(m_logger.sub_1402a4550() - 1U);
    return last < 0 ? -1 : (std::min)(last, m_selected_index);
}

const wchar_t* LogScrollView::sub_1402a2820() const {
    int index = ClampedIndex();
    if (index >= 0 && m_logger.sub_1402a46d0(index) != 0) {
        return m_logger.sub_1402a4590(index);
    }
    return nullptr;
}

const wchar_t* LogScrollView::sub_1402a2880() const {
    int index = ClampedIndex();
    if (index >= 0 && m_logger.sub_1402a46d0(index) != 0) {
        return m_logger.sub_1402a4560(index);
    }
    return nullptr;
}

unsigned int LogScrollView::sub_1402a28e0() const {
    return m_logger.sub_1402a4550() != 0 ? m_logger.sub_1402a4550() - 1U : 0;
}

void LogScrollView::sub_1402a2a70(void* context, int value,
                                ScrollContext* scroll_context, int last_value) {
    sub_1402a2720();
    sub_1402a2910(&m_log_oggy, context, value);
    m_logger.m_context = scroll_context;
    sub_1402a32c0(last_value);
}

int LogScrollView::sub_1402a2cc0() const {
    int index = ClampedIndex();
    return index < 0 ? 0 : m_logger.sub_1402a46d0(index);
}

void LogScrollView::sub_1402a2d10() {
    if (m_logger.m_context) {
        int control = sub_1402f2460(g_141568158);
        int current = m_logger.m_context->sub_1402a44e0();
        if (current != m_input_cache || control != dat_14148d900) {
            m_input_cache = current;
            if (m_flag_a8 == 0) m_flag_a8 = m_fallback_request;
        }
    }
}

void LogScrollView::sub_1402a2d80(int request, int force) {
    if (m_flag_a8 == 0 || force != 0) m_flag_a8 = request;
}

void LogScrollView::sub_1402a2da0(unsigned int position) {
    if (m_logger.sub_1402a4550() >= 1U) {
        unsigned int line = position - m_line_count + 1U;
        std::wstring text;
        for (unsigned int i = 0; i < m_line_count; ++i, ++line) {
            if (i != 0) text.append(dat_140f9eda0, 4);
            if (static_cast<int>(line) >= 0) {
                unsigned char color[4];
                m_logger.sub_1402a44f0(color, static_cast<int>(line));
                wchar_t formatted[8];
                sub_1401be840(formatted, 8, dat_140f86f70,
                              color[2], color[1], color[0]);
                text.append(dat_140f9edb0, 14);
                text.append(formatted);
                text.append(dat_140f86f8c, 2);
                text.append(m_logger.sub_1402a4590(static_cast<int>(line)));
                text.append(dat_140f9edd0, 2);
                text.append(m_logger.sub_1402a4560(static_cast<int>(line)));
            }
        }
        // Existing exact callers use assignment and bind the no-length helper.
        text = sub_1402e5260(text.c_str(), 28, 1, -1, -1);
        sub_1402a25b0(&m_log_oggy, text.c_str());
        auto* object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
        OggyValueABI values[2];
        object->table->slot38(object, m_log_oggy.m_unknown30, values, 0, nullptr);
        unsigned int count = static_cast<unsigned int>(values[0].number);
        if (count > 2U) {
            values[0].type = 4;
            values[0].number = 0.0;
            values[1].type = 4;
            values[1].number = static_cast<double>(count - 2U);
            object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
            object->table->slot38(object, m_log_oggy.m_unknown28, nullptr, 2, values);
        }
        object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
        object->table->slot38(object, m_log_oggy.m_unknown40, nullptr, 0, nullptr);
        m_selected_index = static_cast<int>(position);
    } else {
        m_selected_index = 0;
    }
}

void LogScrollView::sub_1402a3640(int enabled) {
    if (m_flag_a8 != 0) sub_1402a32c0(m_flag_a8);
    if (enabled != 0 &&
        ((static_cast<InputStateABI*>(sub_1402eeec0())->flags6c & 0x80000) != 0 ||
         XG::Drv::Keybd::IsKeyDown(0xcf) != 0)) {
        int index = ClampedIndex();
        if (index >= 0 && m_logger.sub_1402a46d0(index) != 0) {
            sub_14077a750()->sub_14077a7e0(*m_logger.sub_1402a45c0(ClampedIndex()));
        }
    }
    if (m_log_oggy.m_handle) {
        auto* object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
        object->table->slot1(object);
    }
}

}}}}
