#pragma once
#include "Game/Menu/ButtonGuide.h"

namespace XG { namespace Game { namespace Menu {
// Quest theme banner (QTHEME.iggy). RTTI names Menu::OggyBase as the only
// parent; owners 0x140394d70 and 0x1407f2910 allocate and construct it.
// GUESS: method and member names.
class QTheme : public OggyBase {
public:
    QTheme(int with_guide, int slot7, int show_mode);  // 0x140596550
    ~QTheme() override {                               // inlined in ??_G 0x140596690
        if (m_guide != nullptr) {
            delete m_guide;
            m_guide = nullptr;
        }
    }
    void vf09(float elapsed) override;                 // 0x1405967c0
    void vf11(Eva::EmDrawContext* ctx) override;       // 0x140596730

    void ShowSlot8();  // 0x1405967a0: UI slot 8 = 1
    void ShowSlot9();  // 0x1405967b0: UI slot 9 = 1

private:
    void Refresh();    // 0x140596850

public:
    unsigned char m_unknown1d8[8];
    int m_show_mode;        // +0x1e0: nonzero selects slot 0 from the quest type
    int m_slot7;            // +0x1e4
    int m_quest_type;       // +0x1e8: copied from dat_14157f2b8 +0x24
    int m_quest_id;         // +0x1ec: copied from dat_14157f2b8 +0x28
    ButtonGuide* m_guide;   // +0x1f0
    int m_draw_delay;       // +0x1f8: frames skipped before drawing
    unsigned char m_unknown1fc[4];
};
static_assert(sizeof(QTheme) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
