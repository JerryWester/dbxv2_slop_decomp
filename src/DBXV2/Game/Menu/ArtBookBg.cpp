#include "XG/Heap.h"
#include "Game/Menu/ArtBookBg.h"
#include <cstddef>
#include <cstring>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(ArtBookBg, m_shown1e0) == 0x1e0, "shown state");

// GUESS: external helper/global names.
extern const char* const g_art_book_bg_resources[2];  // dat_1414ba740: ARTBOOK_BG.iggy, .iggytex
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
int sub_14066d5a0(OggyBase* self);
int sub_1402ab540(char* destination, std::size_t capacity, const char* format, ...);

inline void ArtBookBg::PlayLabel(const char* label) {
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

ArtBookBg::ArtBookBg() : OggyBase(2, 1), m_shown1e0(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_art_book_bg_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void ArtBookBg::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
            sub_1402c82a0(this, 0, 0);
            m_shown1e0 = 1;
            PlayLabel("start");
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
