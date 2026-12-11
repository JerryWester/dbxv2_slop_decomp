#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// External job cleanup run before Menu::OggyBase destruction.
void sub_1402c7810(Common::OggyBase* self);

// Title menu background (ttl/BG_MENU.iggy). RTTI names Menu::OggyBase as the
// only parent; the owner (sub_1408d4860) allocates 0x210 bytes and constructs
// it. vf09 runs a two-entry state table. GUESS: method and member names.
class TtlMenuBg : public OggyBase {
public:
    TtlMenuBg();                       // 0x1408bffa0
    ~TtlMenuBg() override {            // inlined in ??_G 0x1408c0090
        sub_1402c7810(this);
    }
    void vf09(float elapsed) override;  // 0x1408c0100
    // Slot 11 is the ICF-shared body 0x1404c2060.
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_visible1e0 != 0) {
            OggyBase::vf11(ctx);
        }
    }

private:
    typedef void (TtlMenuBg::*State)(float elapsed);
    void StateLoad(float elapsed);  // 0x1408c0130
    void StateRun(float elapsed);   // 0x1408c0170

public:
    unsigned char m_unknown1d8[8];
    int m_visible1e0;    // +0x1e0, nonzero: update and draw the movie
    int m_state1e4;      // +0x1e4, index into m_states1e8
    State m_states1e8[2];  // +0x1e8
    unsigned char m_unknown208[8];
};
static_assert(sizeof(TtlMenuBg) == 0x210, "observed owning allocation");
}}}  // namespace XG::Game::Menu
