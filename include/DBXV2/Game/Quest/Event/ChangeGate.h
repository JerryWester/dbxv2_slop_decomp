#pragma once
#include "Game/Quest/ChangeEvent.h"

#include <vector>

namespace XG {
namespace Game {
namespace Quest {
namespace Event {

// GUESS: names. A gate closed by a lock: the stage, its target and state 2.
struct ChangeGateEntry {
    ChangeGateEntry(int stage, int target, int state) : m_stage(stage), m_target(target), m_state(state) {}

    int m_stage;
    int m_target;
    int m_state;
};

// RTTI ChangeGate (vtable dat_14110b840; base ChangeEvent; AreaChange holds
// one). Moves a player through the gate they stand at: it checks that the
// gate is open, plays the enter motion and warps the player to the gate's
// destination. It also keeps the gates locked by the quest ("AreaChange::
// GateLock" and "GateOpen" in its messages). GUESS: slot names.
class ChangeGate : public ChangeEvent {
public:
    ChangeGate();  // 0x1407c9180
    ~ChangeGate() override {  // inlined into the deleting destructor 0x1407c91d0
        m_locked08.clear();
        m_closed20.clear();
    }

    int vf01(ChangeChara* chara) override;   // 0x1407c9620: can the character use its gate
    int vf02(ChangeChara* chara, int target) override;   // 0x1407c9730: may it pass in this area
    int vf03(ChangeChara* chara) override;   // 0x1407c95c0: the gate's target
    void vf04(ChangeChara* chara) override;  // 0x1407c9b50: enter the gate
    int vf05(ChangeChara* chara) override;   // 0x1407c9940: has the enter motion ended
    int vf06() override { return 1; }        // ICF 0x14001fa10
    int vf07() override { return 4; }        // ICF 0x140087040
    void vf09() override;                    // 0x1407c95a0
    void vf10(ChangeChara* chara) override;  // 0x1407c99b0: leave the gate
    int vf11(ChangeChara* chara) override;   // 0x1407c98f0: has the leave motion ended
    int vf13() override { return 1; }        // ICF 0x14001fa10

    void Lock(short gate, int mode);       // 0x1407c9840
    void Unlock(short gate);               // 0x1407c9850
    int IsGateOpen(int stage, int target);  // 0x1407c9870

protected:
    void SetGateLock(short gate, short state, int mode);  // 0x1407c9250

    std::vector<short> m_locked08;             // +0x08: the locked gates
    std::vector<ChangeGateEntry> m_closed20;  // +0x20: the gates closed by them
    const char* m_name38;                      // +0x38: the gate being entered
};

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
