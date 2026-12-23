#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// Plays one of nine fixed combos of light and heavy blows (RTTI, vtable
// 0x140f67e00). GUESS: the member names.
class AIBehaviorCommonCombo : public IAiBehavior {
public:
    explicit AIBehaviorCommonCombo(int combo);  // 0x1400887c0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140088810
    virtual int GetId() const override { return 2; }  // 0x140088800, a shared body
    virtual int vf03(Fix16 seconds, BattleAIMemory& memory);  // 0x140088830

private:
    void Reset() {
        m_step = 0;
        m_press_time = 0.0f;
        m_charge_time = 0.0f;
        m_last_action = 0;
        m_charge = 0;
    }

    static void Press(BattleAIMemory& memory, unsigned int buttons);

    int m_combo;           // +0x08, row of the tables
    int m_step;            // +0x0c, blows that were done
    float m_press_time;    // +0x10, until the button is pressed again
    float m_charge_time;   // +0x14, how long the charged blow is still held
    int m_last_action;     // +0x18, action of the last blow
    int m_hit_action;      // +0x1c, action of the last blow that hit
    int m_charge;          // +0x20, the blow is being charged
    int m_first;           // +0x24, the end of the combo was not reported yet
    int m_hit;             // +0x28, the blow hit the target
    int m_countered;       // +0x2c, the target answered
    int m_unk30;           // +0x30, action 0x1b3 came instead of the first blow
    int m_can_go_on;       // +0x34, the next blow may be entered
    int m_has_next;        // +0x38, the commands have a blow after this one
    int m_charged;         // +0x3c, the charge is over
    int m_unk40;           // +0x40, action 0x14a came instead of the first blow
};
static_assert(sizeof(AIBehaviorCommonCombo) == 0x48, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
