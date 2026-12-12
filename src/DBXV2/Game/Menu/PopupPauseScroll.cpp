#include "XG/Heap.h"
#include "Game/Menu/PopupPauseScroll.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);

extern const char* g_popup_pause_scroll_files[2];  // dat_1414bfc60: POPUP_PAUSE_CEBANK.iggy, .iggytex
extern const char* g_language_codes[17];           // dat_1414bfcf0: "ja", "en", ..., "dummy"
extern const int g_popup_pause_scroll_items0[];    // dat_1410e3240, at least 17 ids
extern const int g_popup_pause_scroll_items1[];    // dat_1410e3290, at least 17 ids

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
