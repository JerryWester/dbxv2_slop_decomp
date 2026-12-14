#pragma once

namespace XG {
namespace Game {
namespace Quest {

// GUESS: name. The battle character of a player slot (a Battle::Mob).
struct ChangeChara;

// RTTI ChangeEvent (vtable dat_14110bc38): base of the quest change events
// (Event/ChangeFade, ChangeFadeBlow, ChangeGate, ChangeRecovery). The
// constructor and destructor are out of line (the subclasses call them);
// every other slot is an ICF-folded default. Slots 1-5, 10 and 11 take the
// character (ChangeGate reads it in each); AreaChange passes slot 2 the
// target area too. GUESS: slot names and the other
// parameters (only the vtable layout and the defaults are confirmed).
class ChangeEvent {
public:
    ChangeEvent();           // 0x1407cb290
    virtual ~ChangeEvent();  // 0x1407cb2a0; deleting 0x1407cb2b0

    virtual int vf01(ChangeChara* chara) { return 0; }
    virtual int vf02(ChangeChara* chara, int target) { return 0; }
    virtual int vf03(ChangeChara* chara) { return -1; }
    virtual void vf04(ChangeChara* chara) {}
    virtual int vf05(ChangeChara* chara) { return 1; }
    virtual int vf06() { return 0; }
    virtual int vf07() { return 2; }
    virtual int vf08() { return 0; }
    virtual void vf09() {}
    virtual void vf10(ChangeChara* chara) {}
    virtual int vf11(ChangeChara* chara) { return 1; }
    virtual void vf12() {}
    virtual int vf13() { return 0; }
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
