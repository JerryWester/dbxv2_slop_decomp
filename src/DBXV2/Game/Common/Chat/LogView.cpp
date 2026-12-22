#include "XG/Heap.h"
#include "Game/Common/Chat/LogView.h"
#include <string>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace {
struct OggyManagerABI;
struct OggyManagerVTableABI {
    void* unreviewed_slots0_24[25];
    void (*slot25)(OggyManagerABI*, void*);
};
struct OggyManagerABI { const OggyManagerVTableABI* table; };
struct OggyValueABI {
    unsigned int type;
    unsigned int unknown04;
    unsigned __int64 unknown08;
    double number;
    unsigned __int64 unknown18;
};
static_assert(sizeof(OggyValueABI) == 0x20, "owned tagged stride");
static_assert(offsetof(OggyValueABI, number) == 0x10, "owned numeric value");
struct OggyObjectABI;
struct OggyObjectVTableABI {
    void* unreviewed_slot0;
    void (*slot1)(OggyObjectABI*);
    void* unreviewed_slots2_5[4];
    void (*slot6)(OggyObjectABI*);
    void (*slot7)(OggyObjectABI*);
    void* unreviewed_slots8_37[30];
    void (*slot38)(OggyObjectABI*, unsigned __int64, OggyValueABI*,
                   int, const OggyValueABI*);
};
struct OggyObjectABI { const OggyObjectVTableABI* table; };
static_assert(offsetof(OggyManagerVTableABI, slot25) == 0xc8, "owned release slot");
static_assert(offsetof(OggyObjectVTableABI, slot6) == 0x30, "owned begin slot");
static_assert(offsetof(OggyObjectVTableABI, slot7) == 0x38, "owned end slot");
static_assert(offsetof(OggyObjectVTableABI, slot38) == 0x130, "owned invoke slot");
}

extern "C" void* sub_140790710();

namespace XG { namespace Game { namespace Sound {
// Established game-owned contract, as in the verified ScrollView/TtlSoundUtil.
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity,
                     void* listener, void* forward, float maximum,
                     int attack_ms, int bypass, int flags);
}}}

namespace XG { namespace Game { namespace Common { namespace Chat {
// Address identities and owned append lengths only; original contents unread.
extern const wchar_t dat_140f9ed78[];
extern const wchar_t dat_140f9ed88[];
extern const wchar_t dat_140f9eda0[];
extern const wchar_t dat_140f9edb0[];
extern const wchar_t dat_140f86f70[];
extern const wchar_t dat_140f86f8c[];
extern const wchar_t dat_140f9edd0[];
void sub_1402a2680(LogOggy* object, void* context);
void sub_1402a2910(LogOggy* object, void* context, int value);
void sub_1402a25b0(LogOggy* object, const wchar_t* text);
void sub_1401be840(wchar_t* output, std::size_t count, const wchar_t* format, ...);
const wchar_t* sub_1402e5260(const wchar_t* text, int first, int second,
                            int third, int fourth);

LogView::LogView() {
    m_log_oggy.m_handle = nullptr;
    m_log_oggy.m_unknown10 = 0;
    m_log_oggy.m_unknown18 = 0;
    m_log_oggy.m_unknown20 = 0;
    m_log_oggy.m_unknown28 = 0;
    m_log_oggy.m_unknown30 = 0;
    m_log_oggy.m_unknown38 = 0;
    m_log_oggy.m_unknown40 = 0;
    m_log_oggy.m_unknown48 = 0;
    sub_1402a27b0();
}

inline LogView::~LogView() {
    sub_1402a27b0();
}

void LogView::sub_1402a2710(void* context) {
    sub_1402a2680(&m_log_oggy, context);
}

void LogView::sub_1402a27b0() {
    m_logger = nullptr;
    m_capacity = 0;
    m_revision = 0;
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
}

void LogView::sub_1402a2ad0(void* context, int value, void* extra) {
    sub_1402a27b0();
    sub_1402a2910(&m_log_oggy, context, value);
    m_logger = static_cast<Logger*>(extra);
    m_capacity = 0;
    m_revision = m_logger->sub_1402a44e0() - 1U;
    auto* object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
    object->table->slot6(object);
    std::wstring text;
    text = dat_140f9ed78;
    m_capacity = 0;
    for (;;) {
        sub_1402a25b0(&m_log_oggy, text.c_str());
        OggyValueABI result;
        object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
        object->table->slot38(object, m_log_oggy.m_unknown30, &result, 0, nullptr);
        if (static_cast<unsigned int>(result.number) > 1U) break;
        ++m_capacity;
        text.append(dat_140f9ed88, 8);
    }
    object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
    object->table->slot38(object, m_log_oggy.m_unknown10, nullptr, 0, nullptr);
    object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
    object->table->slot7(object);
}

void LogView::sub_1402a3790(float transition) {
    if (m_logger) {
        if (m_logger->sub_1402a44e0() != m_revision) {
            m_revision = m_logger->sub_1402a44e0();
            if (m_revision != 0U) {
                std::wstring text;
                unsigned int blank_lines = 0;
                if (m_logger->sub_1402a4550() < m_capacity) {
                    blank_lines = m_capacity - m_logger->sub_1402a4550();
                }
                unsigned int start;
                unsigned int lines;
                // The getter may reenter the view: observe capacity after it returns.
                unsigned int available = m_logger->sub_1402a4550();
                if (available >= m_capacity) {
                    lines = m_capacity;
                    start = m_logger->sub_1402a4550() - lines;
                } else {
                    start = 0;
                    lines = m_logger->sub_1402a4550();
                }
                for (std::size_t i = 0; i < blank_lines; ++i) {
                    text.append(dat_140f9eda0, 4);
                }
                for (std::size_t i = 0; i < lines; ++i, ++start) {
                    unsigned char color[4];
                    m_logger->sub_1402a44f0(color, static_cast<int>(start));
                    wchar_t formatted[8];
                    sub_1401be840(formatted, 8, dat_140f86f70,
                                  color[2], color[1], color[0]);
                    if (!text.empty()) text.append(dat_140f9eda0, 4);
                    text.append(dat_140f9edb0, 14);
                    text.append(formatted);
                    text.append(dat_140f86f8c, 2);
                    text.append(m_logger->sub_1402a4590(static_cast<int>(start)));
                    text.append(dat_140f9edd0, 2);
                    text.append(m_logger->sub_1402a4560(static_cast<int>(start)));
                }
                text = sub_1402e5260(text.c_str(), 28, 1, -1, -1);
                sub_1402a25b0(&m_log_oggy, text.c_str());
                OggyValueABI values[2];
                auto* object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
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
                Sound::CreateAndPlayCue(0, 9, -1, nullptr, nullptr, nullptr,
                                        nullptr, -1.0f, 0, 0, 0);
            }
        }
        OggyValueABI argument;
        argument.type = 4;
        argument.number = static_cast<double>(transition);
        auto* object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
        object->table->slot38(object, m_log_oggy.m_unknown48, nullptr, 1, &argument);
        if (m_log_oggy.m_handle) {
            object = static_cast<OggyObjectABI*>(m_log_oggy.m_handle);
            object->table->slot1(object);
        }
    }
}

}}}}
