#include "XG/Heap.h"
#include "Game/Menu/GaugeSatiety.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(GaugeSatiety, m_value1f0) == 0x1f0, "gauge value");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);

extern const char* g_gauge_satiety_files[2];  // dat_1414bb910: GAUGE_MA.iggy, .iggytex

GaugeSatiety::GaugeSatiety()
    : OggyBaseSe(2, 4), m_value1f0(0), m_in_done1f4(1), m_playing_out1f8(0), m_out_done1fc(1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_gauge_satiety_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_shop_text", 1);
    OggyBase::vf05();
}

void GaugeSatiety::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_in_done1f4 = 1;
        break;
    case 1:
        m_out_done1fc = 1;
        break;
    }
}

void GaugeSatiety::PlayOut() {
    m_playing_out1f8 = 1;
    sub_1402c82a0(this, 2, 0);
}

void GaugeSatiety::SetValue(int value) {
    m_value1f0 = value;
    sub_1402c82a0(this, 0, value + 1);
    sub_1402c8340(this, 3, sub_14066d170(this, L"ITM_STR_07_000", 0, 0));
    m_playing_out1f8 = 0;
}

void GaugeSatiety::Reset(int value) {
    m_value1f0 = value;
    m_in_done1f4 = 0;
    m_out_done1fc = 0;
    sub_1402c82a0(this, 1, value + 1);
}

void GaugeSatiety::vf09(float elapsed) {
    if (IsSuspended()) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
