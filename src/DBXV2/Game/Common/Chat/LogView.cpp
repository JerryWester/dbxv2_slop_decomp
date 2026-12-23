#include "XG/Heap.h"
#include "Game/Common/Chat/LogView.h"
#include <string>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

struct OggyValueABI {
    unsigned int type;
    unsigned int unknown04;
    unsigned __int64 unknown08;
    union {
        double number;
        unsigned int word;
        const char* string;
        const wchar_t* wide_string;
    };
    int length;
    unsigned int unknown1c;
};
static_assert(sizeof(OggyValueABI) == 0x20, "owned tagged stride");
static_assert(offsetof(OggyValueABI, number) == 0x10, "owned numeric value");
// GUESS: interfaces of the provider, as in LogWindow.cpp. Only the slots used
// here have a signature.
class WindowObject {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;  // one step
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;  // begin
    virtual void vf07() = 0;  // end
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
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38(unsigned __int64 id, OggyValueABI* result, int count, const OggyValueABI* arguments) = 0;
};
class WindowManager {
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
    virtual void vf25(WindowObject* window) = 0;
};

WindowManager* sub_140790710();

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

// GUESS: small operations of LogOggy that are expanded here; their values are
// locals of their own, as the stack of the two functions below shows.
inline unsigned int LogOggy::GetLineNum() {
    OggyValueABI result;
    static_cast<WindowObject*>(m_handle)->vf38(m_unknown30, &result, 0, nullptr);
    return static_cast<unsigned int>(result.number);
}

inline void LogOggy::SetLines(unsigned int first, unsigned int last) {
    OggyValueABI values[2];
    values[0].type = 4;
    values[0].number = static_cast<double>(first);
    values[1].type = 4;
    values[1].number = static_cast<double>(last);
    static_cast<WindowObject*>(m_handle)->vf38(m_unknown28, nullptr, 2, values);
}

inline void LogOggy::SetAlpha(float alpha) {
    OggyValueABI argument;
    argument.type = 4;
    argument.number = static_cast<double>(alpha);
    static_cast<WindowObject*>(m_handle)->vf38(m_unknown48, nullptr, 1, &argument);
}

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
        sub_140790710()->vf25(static_cast<WindowObject*>(m_log_oggy.m_handle));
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
    static_cast<WindowObject*>(m_log_oggy.m_handle)->vf06();
    std::wstring text(dat_140f9ed78);
    m_capacity = 0;
    for (;;) {
        sub_1402a25b0(&m_log_oggy, text.c_str());
        if (m_log_oggy.GetLineNum() > 1U) break;
        ++m_capacity;
        text.append(dat_140f9ed88, 8);
    }
    static_cast<WindowObject*>(m_log_oggy.m_handle)->vf38(m_log_oggy.m_unknown10, nullptr, 0, nullptr);
    static_cast<WindowObject*>(m_log_oggy.m_handle)->vf07();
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
                if (m_logger->sub_1402a4550() >= m_capacity) {
                    start = m_logger->sub_1402a4550() - m_capacity;
                    lines = m_capacity;
                } else {
                    start = 0;
                    lines = m_logger->sub_1402a4550();
                }
                for (unsigned int i = 0; i < blank_lines; ++i) {
                    text.append(dat_140f9eda0, 4);
                }
                for (unsigned int i = 0; i < lines; ++i, ++start) {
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
                unsigned int count = m_log_oggy.GetLineNum();
                if (count > 2U) m_log_oggy.SetLines(0, count - 2U);
                static_cast<WindowObject*>(m_log_oggy.m_handle)->vf38(m_log_oggy.m_unknown40, nullptr, 0, nullptr);
                Sound::CreateAndPlayCue(0, 9, -1, nullptr, nullptr, nullptr,
                                        nullptr, -1.0f, 0, 0, 0);
            }
        }
        m_log_oggy.SetAlpha(transition);
        if (m_log_oggy.m_handle) {
            static_cast<WindowObject*>(m_log_oggy.m_handle)->vf01();
        }
    }
}

}}}}
