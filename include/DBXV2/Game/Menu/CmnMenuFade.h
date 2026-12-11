#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Menu background fade (BGFADE.iggy). RTTI names Menu::OggyBase as the only
// parent; owners (MenuOption::vf18, LoadBGCustom::vf03, ...) allocate 0x1f0
// bytes and construct it. GUESS: method and member names.
class CmnMenuFade : public OggyBase {
public:
    CmnMenuFade();                                   // 0x140662f10
    ~CmnMenuFade() override {}                       // inlined in ??_G 0x140662fb0
    void vf09(float elapsed) override;               // 0x140663090
    // Slot 11 is a shared ICF tail call to Menu::OggyBase::vf11 (0x140196d00).
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf17(const OggyEventPrefix* event) override;  // 0x140663000

    void Hide();   // 0x140663020
    void Start();  // 0x140663050

    unsigned char m_unknown1d8[8];
    int m_state1e0;  // +0x1e0: 0 loading, 1 opened, 2 started, 3 hidden
    unsigned char m_unknown1e4[0x0c];
};
static_assert(sizeof(CmnMenuFade) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
