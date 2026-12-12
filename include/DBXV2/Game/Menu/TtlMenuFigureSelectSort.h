#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Sort window of the TTL figure select menu (TTL_MNU_FCUS_02 captions),
// created by TtlMenuFigureSelect (0x240 bytes). RTTI names Menu::OggyBaseSe as
// the only parent. vf09 runs a four-entry state table. Slot 11 is the folded
// Menu::OggyBase::vf11 forwarder. GUESS: method, state and member names.
class TtlMenuFigureSelectSort : public OggyBaseSe {
public:
    TtlMenuFigureSelectSort(int category, int order);  // 0x1408bab40
    ~TtlMenuFigureSelectSort() override;               // inlined in ??_G 0x1408bac60
    void vf09(float elapsed) override;                 // 0x1408bad10
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf17(const OggyEventPrefix* event) override;  // 0x1408bacc0

    void GetSelection(int* category, int* order) const;  // 0x1408bacf0

private:
    typedef int (TtlMenuFigureSelectSort::*StateProc)(float elapsed);
    int StateOpen(float elapsed);   // [0] 0x1408bad60
    int StateIdle(float elapsed) { return 0; }  // [1] folded return-0 copy
    // [2] folded with TtlFigureCustomStatus::StateClose (0x1408b2060)
    int StateClose(float elapsed) {
        m_state1f0 = 3;
        return 0;
    }
    int StateDone(float elapsed) { return 1; }  // [3] folded return-1 copy

    int m_state1f0;            // +0x1f0, index into m_states200
    int m_category1f4;         // +0x1f4, UI slot 11; event row 0
    int m_order1f8;            // +0x1f8, UI slot 12; event row 1
    unsigned char m_pad1fc[4];
    StateProc m_states200[4];  // +0x200
};
static_assert(sizeof(TtlMenuFigureSelectSort) == 0x240, "observed owning allocation");
}}}  // namespace XG::Game::Menu
