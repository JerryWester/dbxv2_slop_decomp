#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Satiety gauge of the food-select menu (GAUGE_MA.iggy). RTTI names
// Menu::OggyBaseSe as the only parent; FoodSelect's constructor
// (0x14052e9c0) allocates 0x200 bytes and constructs it. Own virtuals: ??_G,
// vf09 (folded with ItemExplain), vf11 (folded, 0x140196d00) and vf17. GUESS: method and member names.
class GaugeSatiety : public OggyBaseSe {
public:
    GaugeSatiety();                     // 0x14052f420
    ~GaugeSatiety() override {}         // inlined in ??_G 0x14052f500
    void vf09(float elapsed) override;                 // 0x14052f610
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf17(const OggyEventPrefix* event) override;  // 0x14052f550

    void PlayOut();               // 0x14052f580
    void SetValue(int value);     // 0x14052f5a0
    void Reset(int value);        // 0x14052f5f0

    int m_value1f0;      // +0x1f0, last value written to UI slot 0 or 1 (minus 1)
    int m_in_done1f4;    // +0x1f4, set by movie event 0
    int m_playing_out1f8;  // +0x1f8, set by PlayOut, cleared by SetValue
    int m_out_done1fc;   // +0x1fc, set by movie event 1
};
static_assert(sizeof(GaugeSatiety) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
