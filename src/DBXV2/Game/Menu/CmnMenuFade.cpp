#include "XG/Heap.h"
#include "Game/Menu/CmnMenuFade.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(CmnMenuFade, m_state1e0) == 0x1e0, "fade state");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_14066d830(OggyBase* self, int mask, int enabled);

extern const char* g_cmn_menu_fade_files[2];  // dat_1414bfab0: BGFADE.iggy, .iggytex

CmnMenuFade::CmnMenuFade() : OggyBase(2, 2), m_state1e0(0) {
    sub_1402c8040(this, 0, g_cmn_menu_fade_files[0], 1, 0);
    sub_1402c8040(this, 1, g_cmn_menu_fade_files[1], 1, 0);
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void CmnMenuFade::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    if (static_cast<int>(event->first_number) == 0) {
        sub_14066d830(this, 1, 1);
    }
}

void CmnMenuFade::Hide() {
    sub_1402c82a0(this, 1, 0);
    m_state1e0 = 3;
}

void CmnMenuFade::Start() {
    sub_1402c82a0(this, 0, 0);
    m_state1e0 = 2;
    sub_14066d830(this, 1, 0);
}

void CmnMenuFade::vf09(float elapsed) {
    OggyBase::vf09(elapsed);
    if (m_state1e0 == 0 && OggyBase::vf07()) {
        OggyBase::vf08(1, -1, -1);
        m_state1e0 = 1;
    }
}
}}}  // namespace XG::Game::Menu
