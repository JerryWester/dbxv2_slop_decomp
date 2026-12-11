#include "XG/Heap.h"
#include "Game/Menu/LobbyHudChapter.h"
#include <cstddef>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(LobbyHudChapter, m_frame1f0) == 0x1f0, "chapter frame");
static_assert(offsetof(LobbyHudChapter, m_text1f8) == 0x1f8, "chapter text");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
int sub_14066d5a0(OggyBase* self);

extern const char* g_lobby_hud_chapter_files[2];  // dat_1414bc280: LOBYHUD_CHAPTER.iggy, .iggytex

LobbyHudChapter::LobbyHudChapter() : OggyBaseSe(2, 2), m_frame1f0(-1) {
    m_text1f8.clear();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_lobby_hud_chapter_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

static inline int ChapterFrame(int kind) {
    switch (kind) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 3;
    case 3:
        return 4;
    case 4:
        return 5;
    default:
        return -1;
    }
}

void LobbyHudChapter::SetChapter(int kind, const wchar_t* text) {
    int frame = ChapterFrame(kind);
    m_frame1f0 = frame == -1 ? 1 : frame;
    m_text1f8.assign(text);
}

void LobbyHudChapter::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
            const wchar_t* text = m_text1f8.c_str();
            sub_1402c82a0(this, 0, m_frame1f0);
            sub_1402c8340(this, 1, text);
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
