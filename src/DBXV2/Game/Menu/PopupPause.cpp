#include "XG/Heap.h"
#include "Game/Menu/PopupPause.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, int value);
int sub_140675d00(int mode, int choice);  // item id of a mode's choice, or -1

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

void PopupPause::RaiseSlot13() {
    sub_1402c82a0(this, 13, 1);
}

int PopupPause::GetSelectedItem() const {
    return sub_140675d00(m_mode1f0, m_choice1f4);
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
