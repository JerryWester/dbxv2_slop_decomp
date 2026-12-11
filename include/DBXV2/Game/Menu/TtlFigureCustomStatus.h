#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: name. Five 32-bit status values written to consecutive UI slots.
struct TtlFigureStatusValues {
    int values[5];
};

// Figure status panel of the TTL figure customize menus (CUSTOM_STATUS.iggy),
// created by TtlFigureCustomLevel and TtlFigureCustomMix (0x240 bytes). RTTI
// names Menu::OggyBaseSe as the only parent. vf09 runs a four-entry state
// table. GUESS: method, state and member names.
class TtlFigureCustomStatus : public OggyBaseSe {
public:
    TtlFigureCustomStatus();                 // 0x1408b1d40
    ~TtlFigureCustomStatus() override {      // inlined in ??_G 0x1408b1e60
        vf04();
    }
    void vf09(float elapsed) override;       // 0x1408b2010

    // UI slots 1 and 9..12.
    void SetValues(const TtlFigureStatusValues* values);  // 0x1408b1eb0
    // Slot 3 caption, slot 8 caption (by alt), slot 2 = value, slots 0 and 4..7.
    void SetStatus(int alt, const TtlFigureStatusValues* values, int value);  // 0x1408b1f20

private:
    typedef int (TtlFigureCustomStatus::*StateProc)(float elapsed);
    int StateOpen(float elapsed);   // [0] 0x1408b2070
    int StateIdle(float elapsed) { return 0; }  // [1] folded return-0 copy
    int StateClose(float elapsed);  // [2] 0x1408b2060
    int StateDone(float elapsed) { return 1; }  // [3] folded return-1 copy

    int m_state1f0;              // +0x1f0, index into m_states1f8
    unsigned char m_pad1f4[4];
    StateProc m_states1f8[4];    // +0x1f8
    unsigned char m_unknown238[8];
};
static_assert(sizeof(TtlFigureCustomStatus) == 0x240, "observed owning allocation");
}}}  // namespace XG::Game::Menu
