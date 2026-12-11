#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Profile panel of the TTL figure menus (TTL_PROF.iggy, or EXP.iggy in the
// compact mode), created by TtlMenuFigureSelect and other TTL menus (0x200
// bytes). RTTI names Menu::OggyBaseSe as the only parent. GUESS: method and
// member names.
class TtlMenuProf : public OggyBaseSe {
public:
    explicit TtlMenuProf(int compact);       // 0x1408cc420
    ~TtlMenuProf() override {}               // inlined in ??_G 0x1408cc510
    void vf09(float elapsed) override;       // 0x1408cc7a0

    void SetFlag(int enabled);               // 0x1408cc560: UI slot 11
    // 0x1408cc580 (0x213 bytes): fills the profile slots from the player
    // record, or slots 4/6/7 from the two ids in compact mode. Not yet
    // recovered; it calls many unidentified record helpers.
    void Refresh(int first, int second);

private:
    int m_compact1f0;                        // +0x1f0
    unsigned char m_unknown1f4[0x0c];
};
static_assert(sizeof(TtlMenuProf) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
