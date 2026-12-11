#include "XG/Heap.h"
#include "Game/Menu/QTheme.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(QTheme, m_show_mode) == 0x1e0, "show mode");
static_assert(offsetof(QTheme, m_guide) == 0x1f0, "guide");
static_assert(offsetof(QTheme, m_draw_delay) == 0x1f8, "draw delay");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_140656490(OggyBase* guide, int index, int first, int second);
int sub_1402b9ad0();

struct QThemeQuestState {  // dat_14157f2b8 view; only the copied pair is known
    unsigned char opaque00[0x24];
    int quest_type;
    int quest_id;
};
extern QThemeQuestState* g_14157f2b8;

struct QThemeTextOwner {   // dat_1415681b8 view
    unsigned char opaque000[0x928];
    void* text_table;
};
extern QThemeTextOwner* g_1415681b8;
const wchar_t* sub_1408092d0(void* table, int quest_type, int quest_id, int line);

extern const char* const g_qtheme_files[2];          // dat_1414bc9c0: QTHEME.iggy, .iggytex
extern const wchar_t* const g_qtheme_fallback[3];    // dat_1414bc9d8: L"???" (fullwidth) x3

// GUESS: quest type -> banner kind (0 = type 0, 1 = most types, -1 = none).
static inline int ThemeKind(int quest_type) {
    switch (quest_type) {
    case 0:
        return 0;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 18:
        return 1;
    }
    return -1;
}

QTheme::QTheme(int with_guide, int slot7, int show_mode)
    : OggyBase(2, 11), m_show_mode(show_mode), m_slot7(slot7), m_quest_type(-1), m_quest_id(-1),
      m_guide(nullptr), m_draw_delay(5) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_qtheme_files[i], 1, 1);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    const QThemeQuestState* state = g_14157f2b8;
    m_quest_type = state->quest_type;
    m_quest_id = state->quest_id;
    if (with_guide) {
        m_guide = XG_NEW ButtonGuide();
        sub_140656490(m_guide, 0, 0, 0);
    }
}

void QTheme::vf11(Eva::EmDrawContext* ctx) {
    if (!vf07()) {
        return;
    }
    if (m_guide != nullptr && !m_guide->vf07()) {
        return;
    }
    if (--m_draw_delay >= 0) {
        return;
    }
    m_draw_delay = 0;
    OggyBase::vf11(ctx);
    if (m_guide != nullptr) {
        m_guide->vf11(ctx);
    }
}

void QTheme::ShowSlot8() {
    sub_1402c82a0(this, 8, 1);
}

void QTheme::ShowSlot9() {
    sub_1402c82a0(this, 9, 1);
}

void QTheme::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!vf07()) {
            return;
        }
        if (m_guide != nullptr && !m_guide->vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        Refresh();
    } else {
        OggyBase::vf09(elapsed);
        if (m_guide != nullptr) {
            m_guide->vf09(elapsed);
        }
    }
}

void QTheme::Refresh() {
    int mode = -1;
    if (m_show_mode) {
        mode = ThemeKind(m_quest_type);
    }
    sub_1402c82a0(this, 0, mode);
    sub_1402c82a0(this, 1, m_quest_id);
    const wchar_t* text = sub_1408092d0(g_1415681b8->text_table, m_quest_type, m_quest_id, 0);
    if (text == nullptr) {
        text = g_qtheme_fallback[0];
    }
    sub_1402c8340(this, 2, text);
    text = sub_1408092d0(g_1415681b8->text_table, m_quest_type, m_quest_id, 1);
    if (text == nullptr) {
        text = g_qtheme_fallback[1];
    }
    sub_1402c8340(this, 3, text);
    text = sub_1408092d0(g_1415681b8->text_table, m_quest_type, m_quest_id, 2);
    if (text == nullptr) {
        text = g_qtheme_fallback[2];
    }
    sub_1402c8340(this, 4, text);
    sub_1402c8340(this, 5, L"");
    sub_1402c82a0(this, 6, m_guide != nullptr);
    sub_1402c82a0(this, 7, m_slot7);
    sub_1402c82a0(this, 10, sub_1402b9ad0() != 3 ? 0 : -4);
}
}}}  // namespace XG::Game::Menu
