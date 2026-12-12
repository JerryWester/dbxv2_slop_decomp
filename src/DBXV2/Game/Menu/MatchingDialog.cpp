#include "XG/Heap.h"
#include "Game/Menu/MatchingDialog.h"
#include <cstddef>
#include <cstring>

// Shared out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}  // namespace std

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_1404e94c0(CmnDialog* dialog);   // asks the movie to close
float sub_1404e94d0(CmnDialog* dialog);  // seconds since the dialog opened
int sub_1402aaf50(wchar_t* dst, int count, const char* src, int size);  // UTF-8 to wide
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

// GUESS: names.
struct MatchingMessage {
    int mode;            // dialog mode, see CmnDialog::Open
    int unknown04;       // returned by GetMessageValue04
    int button;          // initially selected button
    int timeout;         // ends by itself after five seconds
    int unknown10;       // sixth argument of CmnDialog::Open
    const wchar_t* key;  // text key
};
extern const MatchingMessage g_matching_messages[0x58];  // dat_1410bfbb0: MCH_DLG_*

MatchingDialog::MatchingDialog()
    : m_message(0), m_open_requested(0), m_timeout_enabled(0), m_close_requested(0), m_delayed_close(0) {
    sub_14066d620(this, "data/msg/menu_matching_text", 1);
    OggyBase::vf05();
}

inline MatchingDialog::~MatchingDialog() {}

void MatchingDialog::RequestClose() {
    m_close_requested = 1;
}

void MatchingDialog::SetText(const wchar_t* text) {
    if (text != nullptr && text[0] != L'\0') {
        m_text = text;
    } else {
        std::wstring().swap(m_text);
    }
}

void MatchingDialog::Open(int message, const char* name, int delayed_close) {
    m_message = message;
    m_open_requested = 1;
    m_timeout_enabled = 0;
    m_close_requested = 0;
    m_delayed_close = delayed_close;
    if (name != nullptr) {
        std::strcpy(m_name, name);
    } else {
        std::memset(m_name, 0, sizeof(m_name));
    }
}

int MatchingDialog::IsCloseRequested() {
    return m_close_requested;
}

int MatchingDialog::GetMessageValue04() {
    return g_matching_messages[m_message].unknown04;
}

void MatchingDialog::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (g_matching_messages[m_message].key == nullptr) {
        sub_14066d830(this, 2, 1);
        sub_14066d830(this, 1, 1);
        return;
    }
    CmnDialog::vf09(elapsed);
    if (!OggyBase::vf07()) {
        return;
    }
    if (m_open_requested) {
        wchar_t name[0x81];
        wchar_t buffer[0x200];
        const wchar_t* text;
        if (std::strlen(m_name) > 0) {
            sub_1402aaf50(name, 0x81, m_name, 0);
            sub_1402ab5d0(buffer, 0x200, sub_14066d170(this, g_matching_messages[m_message].key, 0, 0), name);
            text = buffer;
        } else if (m_text.size() > 0) {
            sub_1402ab5d0(buffer, 0x200, sub_14066d170(this, g_matching_messages[m_message].key, 0, 0),
                          m_text.c_str());
            text = buffer;
        } else {
            text = sub_14066d170(this, g_matching_messages[m_message].key, 0, 0);
        }
        CmnDialog::Open(g_matching_messages[m_message].mode, text, g_matching_messages[m_message].button, nullptr,
                        nullptr, g_matching_messages[m_message].unknown10, -1, -1);
        m_open_requested = 0;
        m_timeout_enabled = 1;
        std::wstring().swap(m_text);
    }
    if (m_ui40 == nullptr) {
        return;
    }
    if (m_timeout_enabled && g_matching_messages[m_message].timeout && sub_1404e94d0(this) >= 5.0f) {
        sub_14066d830(this, 2, 1);
        m_timeout_enabled = 0;
    }
    if (m_close_requested &&
        (!m_delayed_close || sub_1404e94d0(this) >= 1.0f || !(sub_1404e94d0(this) > 0.0f))) {
        sub_1404e94c0(this);
        m_close_requested = 0;
    }
}
}}}  // namespace XG::Game::Menu
