#include "XG/Heap.h"
#include "Game/Menu/StpDialog.h"
#include <cstddef>
#include <string>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_1404e94c0(CmnDialog* dialog);   // asks the movie to close
float sub_1404e94d0(CmnDialog* dialog);  // seconds since the dialog opened
int sub_1402aaf50(wchar_t* dst, int count, const char* src, int size);              // UTF-8 to wide
std::string sub_1405f2fe0(int value);  // std::to_string(int), shared out of line in retail
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

// GUESS: names.
struct StpMessage {
    int mode;            // dialog mode, see CmnDialog::Open
    int unknown04;
    int button;          // initially selected button
    int timeout;         // ends by itself after ten seconds
    const wchar_t* key;  // text key
};
enum { kStpMessageCount = 0x16 };
extern const StpMessage g_stp_messages[kStpMessageCount];  // dat_1410ce9c0: STP_DLG_00_0xx

StpDialog::StpDialog()
    : m_message(0), m_open_requested(0), m_timeout_enabled(0), m_close_requested(0), m_number(0),
      m_delayed_close(0), m_closed(0) {
    sub_14066d620(this, "data/msg/menu_stp", 1);
    OggyBase::vf05();
}

inline StpDialog::~StpDialog() {}

int StpDialog::IsClosed() {
    return m_closed;
}

void StpDialog::Open(int message, int number, int delayed_close) {
    // The retail bound admits 0x16, one past the last table entry.
    if (message > 0 && message <= kStpMessageCount) {
        m_message = message;
        m_open_requested = 1;
        m_timeout_enabled = 0;
        m_close_requested = 0;
        m_closed = 0;
        m_number = number;
        m_delayed_close = delayed_close;
    } else {
        sub_14066d830(this, 1, 1);
        sub_14066d830(this, 2, 1);
    }
}

void StpDialog::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (g_stp_messages[m_message].key == nullptr) {
        sub_14066d830(this, 2, 1);
        sub_14066d830(this, 1, 1);
        return;
    }
    CmnDialog::vf09(elapsed);
    if (!OggyBase::vf07()) {
        return;
    }
    if (m_open_requested) {
        wchar_t number[0x40];
        wchar_t buffer[0x200];
        const wchar_t* text;
        if (m_number > 0) {
            {
                std::string digits = sub_1405f2fe0(m_number);
                sub_1402aaf50(number, 0x40, digits.c_str(), 0);
            }
            sub_1402ab5d0(buffer, 0x200, sub_14066d170(this, g_stp_messages[m_message].key, 0, 0), number);
            text = buffer;
        } else {
            text = sub_14066d170(this, g_stp_messages[m_message].key, 0, 0);
        }
        CmnDialog::Open(g_stp_messages[m_message].mode, text, g_stp_messages[m_message].button, nullptr,
                        nullptr, 0, -1, -1);
        m_open_requested = 0;
        m_timeout_enabled = 1;
    }
    if (m_ui40 == nullptr) {
        return;
    }
    if (m_timeout_enabled && g_stp_messages[m_message].timeout && sub_1404e94d0(this) >= 10.0f) {
        sub_14066d830(this, 2, 1);
        m_timeout_enabled = 0;
    }
    if (m_close_requested &&
        (!m_delayed_close || sub_1404e94d0(this) >= 1.0f || !(sub_1404e94d0(this) > 0.0f))) {
        sub_1404e94c0(this);
        m_close_requested = 0;
        m_closed = 1;
    }
}
}}}  // namespace XG::Game::Menu
