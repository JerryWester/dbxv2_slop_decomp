#include "XG/Heap.h"
#include "Game/Menu/LobbyMenuBg.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
// GUESS: external helper/global names and opaque state-test meaning.
extern const char* const g_lobby_menu_bg_resources[2];
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
int sub_14066d5a0(OggyBase* self);
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

LobbyMenuBg::LobbyMenuBg() : OggyBase(2, 0), m_draw_enabled1e0(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_lobby_menu_bg_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void LobbyMenuBg::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
            m_draw_enabled1e0 = 1;
            PlayLabel("start");
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}

void LobbyMenuBg::PlayEnd() {
    PlayLabel("end");
}

void LobbyMenuBg::PlayLabel(const char* label) {
    if (m_ui40 != nullptr) {
        char buffer[16];
        sub_1402ab540(buffer, sizeof(buffer), "%s", label);
        Common::OggyUiValuePrefix argument;
        argument.type = 5;
        argument.string = buffer;
        argument.length = static_cast<int>(std::strlen(buffer));
        m_ui40->interface->invoke(m_ui40, "GotoAndPlayLabel", nullptr, 1, &argument);
    }
}
}}}  // namespace XG::Game::Menu
