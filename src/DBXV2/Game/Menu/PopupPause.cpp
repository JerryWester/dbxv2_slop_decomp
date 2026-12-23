#include "XG/Heap.h"
#include "Game/Menu/PopupPause.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
int GetPopupPauseItem(int mode, int choice);

// The items of the six choices for each mode, one table after the other from dat_1410e2bf8 on.
extern const int g_popup_pause_items00[6];
extern const int g_popup_pause_items01[6];
extern const int g_popup_pause_items02[6];
extern const int g_popup_pause_items03[6];
extern const int g_popup_pause_items04[6];
extern const int g_popup_pause_items05[6];
extern const int g_popup_pause_items06[6];
extern const int g_popup_pause_items07[6];
extern const int g_popup_pause_items08[6];
extern const int g_popup_pause_items09[6];
extern const int g_popup_pause_items10[6];
extern const int g_popup_pause_items11[6];
extern const int g_popup_pause_items12[6];
extern const int g_popup_pause_items13[6];
extern const int g_popup_pause_items14[6];
extern const int g_popup_pause_items15[6];
extern const int g_popup_pause_items16[6];
extern const int g_popup_pause_items17[6];
extern const int g_popup_pause_items18[6];
extern const int g_popup_pause_items19[6];
extern const int g_popup_pause_items20[6];
extern const int g_popup_pause_items21[6];
extern const int g_popup_pause_items22[6];
extern const int g_popup_pause_items23[6];
extern const int g_popup_pause_items24[6];
extern const int g_popup_pause_items25[6];
extern const int g_popup_pause_items26[6];
extern const int g_popup_pause_items27[6];
extern const int g_popup_pause_items28[6];
extern const int g_popup_pause_items29[6];
extern const int g_popup_pause_items30[6];
extern const int g_popup_pause_items31[6];
extern const int g_popup_pause_items32[6];
extern const int g_popup_pause_items33[6];
extern const int g_popup_pause_items34[6];
extern const int g_popup_pause_items35[6];
extern const int g_popup_pause_items36[6];
extern const int g_popup_pause_items37[6];
extern const int g_popup_pause_items38[6];
extern const int g_popup_pause_items39[6];
extern const int g_popup_pause_items40[6];
extern const int g_popup_pause_items41[6];
extern const int g_popup_pause_items42[6];
extern const int g_popup_pause_items43[6];

extern const char* g_popup_pause_files[2];  // dat_1414bfb50: POPUP_PAUSE.iggy, .iggytex

PopupPause::PopupPause()
    : OggyBaseSe(2, 15), m_mode1f0(-1), m_choice1f4(-1), m_raise2b8(0), m_decided2bc(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_popup_pause_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void PopupPause::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_raise2b8 = 1;
        m_decided2bc = 1;
        m_choice1f4 = static_cast<int>(event->first_number);
    }
}

void PopupPause::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    if (static_cast<int>(numbers->first.first_number) == 0) {
        m_choice1f4 = static_cast<int>(numbers->second_number);
    }
}

// Item id of a choice in a mode, -1 for none.
int GetPopupPauseItem(int mode, int choice) {
    if (choice < 0 || choice >= 6) return -1;
    int item = -1;
    switch (mode) {
    case 0: item = g_popup_pause_items00[choice]; break;
    case 1: item = g_popup_pause_items01[choice]; break;
    case 2: item = g_popup_pause_items02[choice]; break;
    case 3: item = g_popup_pause_items03[choice]; break;
    case 4: item = g_popup_pause_items04[choice]; break;
    case 5: item = g_popup_pause_items05[choice]; break;
    case 6: item = g_popup_pause_items06[choice]; break;
    case 7: item = g_popup_pause_items07[choice]; break;
    case 8: item = g_popup_pause_items08[choice]; break;
    case 9: item = g_popup_pause_items09[choice]; break;
    case 10: item = g_popup_pause_items10[choice]; break;
    case 11: item = g_popup_pause_items11[choice]; break;
    case 12: item = g_popup_pause_items12[choice]; break;
    case 13: item = g_popup_pause_items13[choice]; break;
    case 14: item = g_popup_pause_items14[choice]; break;
    case 15: item = g_popup_pause_items15[choice]; break;
    case 16: item = g_popup_pause_items16[choice]; break;
    case 17: item = g_popup_pause_items17[choice]; break;
    case 18: item = g_popup_pause_items18[choice]; break;
    case 19: item = g_popup_pause_items19[choice]; break;
    case 20: item = g_popup_pause_items20[choice]; break;
    case 21: item = g_popup_pause_items21[choice]; break;
    case 22: item = g_popup_pause_items22[choice]; break;
    case 23: item = g_popup_pause_items23[choice]; break;
    case 24: item = g_popup_pause_items24[choice]; break;
    case 25: item = g_popup_pause_items25[choice]; break;
    case 26: item = g_popup_pause_items26[choice]; break;
    case 27: item = g_popup_pause_items27[choice]; break;
    case 28: item = g_popup_pause_items28[choice]; break;
    case 29: item = g_popup_pause_items29[choice]; break;
    case 30: item = g_popup_pause_items30[choice]; break;
    case 31: item = g_popup_pause_items31[choice]; break;
    case 32: item = g_popup_pause_items32[choice]; break;
    case 33: item = g_popup_pause_items33[choice]; break;
    case 34: item = g_popup_pause_items34[choice]; break;
    case 35: item = g_popup_pause_items35[choice]; break;
    case 36: item = g_popup_pause_items36[choice]; break;
    case 37: item = g_popup_pause_items37[choice]; break;
    case 38: item = g_popup_pause_items38[choice]; break;
    case 39: item = g_popup_pause_items39[choice]; break;
    case 40: item = g_popup_pause_items40[choice]; break;
    case 41: item = g_popup_pause_items41[choice]; break;
    case 42: item = g_popup_pause_items42[choice]; break;
    case 43: item = g_popup_pause_items43[choice]; break;
    }
    return item;
}

void PopupPause::RaiseSlot13() {
    sub_1402c82a0(this, 13, 1);
}

int PopupPause::GetSelectedItem() const {
    return GetPopupPauseItem(m_mode1f0, m_choice1f4);
}

int PopupPause::IsDecided() const {
    return m_decided2bc;
}

void PopupPause::OpenWithStates(int mode, const void* messages,
                                const std::vector<int>& enabled, int value) {
    Func6760B0(mode, messages, nullptr, nullptr, value);
    const int count = static_cast<int>(enabled.size());
    for (int i = 0; i < 6; ++i) {
        sub_1402c82a0(this, 7 + i, i < count ? enabled[i] != 0 : 1);
    }
}

void PopupPause::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
        }
        return;
    }
    OggyBase::vf09(elapsed);
    if (m_raise2b8) {
        m_raise2b8 = 0;
        sub_1402c82a0(this, 13, 1);
    }
}
}}}  // namespace XG::Game::Menu
