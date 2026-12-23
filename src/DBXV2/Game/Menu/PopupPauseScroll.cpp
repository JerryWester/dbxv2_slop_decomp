#include "XG/Heap.h"
#include "Game/Menu/PopupPauseScroll.h"
#include "Game/Common/Message/File.h"
#include "Game/Common/StringUtil.h"
#include <cstddef>
#include <cwchar>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);

extern const char* g_popup_pause_scroll_files[2];  // dat_1414bfc60: POPUP_PAUSE_CEBANK.iggy, .iggytex
extern const char* g_language_codes[17];           // dat_1414bfcf0: "ja", "en", ..., "dummy"
extern const char* g_language_messages[16];        // dat_1414bfc70: message names of the languages

namespace {
// Languages in the order of the rows, -2 ends the list. The open function knows the first ones.
const int g_popup_pause_scroll_items0[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -2};  // dat_1410e3240
const int g_popup_pause_scroll_items1[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -2};  // dat_1410e3290

inline int GetItem(int mode, int choice) {
    int item = -1;
    switch (mode) {
    case 0:
        item = g_popup_pause_scroll_items0[choice];
        break;
    case 1:
        item = g_popup_pause_scroll_items1[choice];
        break;
    }
    return item;
}
}  // namespace

PopupPauseScroll::PopupPauseScroll()
    : OggyBaseSe(2, 49), m_mode1f0(-1), m_choice1f4(-1), m_raise478(0), m_decided47c(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_popup_pause_scroll_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void PopupPauseScroll::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_raise478 = 1;
        m_decided47c = 1;
        m_choice1f4 = static_cast<int>(event->first_number);
    }
}

int PopupPauseScroll::GetSelectedItem() const {
    const int mode = m_mode1f0;
    const int choice = m_choice1f4;
    int item = -1;
    switch (mode) {
    case 0:
        item = g_popup_pause_scroll_items0[choice];
        break;
    case 1:
        item = g_popup_pause_scroll_items1[choice];
        break;
    }
    return item;
}

const char* PopupPauseScroll::GetLanguageCode(int language) {
    if (language >= 0 && language < 16) {
        return g_language_codes[language];
    }
    return g_language_codes[16];
}

void PopupPauseScroll::Open(int mode, const Common::Message::MsgData* messages, const void*, const void*,
                            int choice) {
    m_mode1f0 = mode;
    unsigned int count = 0;
    for (int language = GetItem(mode, 0); language != -2; language = GetItem(m_mode1f0, count)) {
        if (language == -1) break;
        const char* name = g_language_messages[language];
        const wchar_t* text = nullptr;
        if (messages) {
            switch (m_mode1f0) {
            case 0:
                text = reinterpret_cast<const wchar_t*>(Common::Message::MsgData::ResolveTextA(messages, name, 0));
                break;
            case 1:
                text = reinterpret_cast<const wchar_t*>(Common::Message::MsgData::ResolveTextA(messages, name, 0));
                break;
            }
        }
        if (text) {
            std::wstring& row = m_text1f8[count];
            row.assign(text, std::wcslen(text));
        } else {
            wchar_t buffer[0x100];
            Common::Utf8ToWide(buffer, 0x100, name, 0);
            std::wstring& row = m_text1f8[count];
            row.assign(buffer, std::wcslen(buffer));
        }
        SetWideStringSlotValue(count + 1, m_text1f8[count].c_str());
        SetStringSlotValue(count + 29, language >= 0 && language < 16 ? g_language_codes[language] : g_language_codes[16]);
        ++count;
    }
    for (unsigned char i = 0; i < 6; ++i) SetIntegerSlotValue(i + 21, 1);
    SetIntegerSlotValue(0, count);
    for (unsigned int i = count; i < 20; ++i) {
        SetStringSlotValue(i + 1, g_language_codes[16]);
        SetStringSlotValue(i + 29, g_language_codes[16]);
    }
    SetIntegerSlotValue(27, 0);
    SetIntegerSlotValue(28, choice);
}

void PopupPauseScroll::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
        }
        return;
    }
    OggyBase::vf09(elapsed);
    if (m_raise478) {
        m_raise478 = 0;
        sub_1402c82a0(this, 27, 1);
    }
}
}}}  // namespace XG::Game::Menu
