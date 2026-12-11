#include "XG/Heap.h"
#include "Game/Menu/TtlMenuBg.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(TtlMenuBg, m_visible1e0) == 0x1e0, "visible flag");
static_assert(offsetof(TtlMenuBg, m_states1e8) == 0x1e8, "state table");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c7560(OggyBase* self, int index, int value);

extern const char* g_ttl_menu_bg_files[2];  // dat_1414c41f8: ttl/BG_MENU.iggy, .iggytex

TtlMenuBg::TtlMenuBg() : OggyBase(2, 2), m_visible1e0(0), m_state1e4(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_menu_bg_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    m_states1e8[0] = &TtlMenuBg::StateLoad;
    m_states1e8[1] = &TtlMenuBg::StateRun;
    sub_1402c7560(this, 0x17, 0);
}

void TtlMenuBg::vf09(float elapsed) {
    (this->*m_states1e8[m_state1e4])(elapsed);
}

void TtlMenuBg::StateLoad(float elapsed) {
    if (vf07()) {
        OggyBase::vf08(1, -1, -1);
        m_state1e4 = 1;
    }
}

void TtlMenuBg::StateRun(float elapsed) {
    if (m_visible1e0 != 0) {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
