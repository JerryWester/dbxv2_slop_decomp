#pragma once
#include "Game/Battle/IAiBehavior.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// Uses the skills of a fighter for the AI: it presses the buttons of a skill,
// holds or taps them and steers it (RTTI, vtable 0x140f67d70). GUESS: all names
// but that of the class.
class AIBehaviorSpecial : public IAiBehavior {
public:
    AIBehaviorSpecial()
        : m_phase08(PHASE_START),
          m_taps0c(0),
          m_started10(0),
          m_acted14(0),
          m_stick20(Eva::EmMathConst::vZero),
          m_finished30(0),
          m_wait34(0.0f),
          m_next38(0.0f),
          m_released3c(0) {}
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x14008d830
    virtual int GetId() const override { return 7; }  // 0x140087050

private:
    enum Phase {
        PHASE_START = 0,
        PHASE_WAIT = 1,  // until the fighter is in the skill
        PHASE_ACT = 2,
        PHASE_END = 3,
    };
    // BattleAIMemory::m_special184.
    enum Step {
        STEP_STOP = -1,
        STEP_PRESS = 2,
        STEP_HOLD = 3,
        STEP_HOLD_AFTER = 4,
        STEP_TAP = 5,
        STEP_TAP_STEER = 6,
        STEP_STEER = 7,
        STEP_SET_1A4 = 8,
        STEP_SET_1A8 = 9,
        STEP_TAP_STEER_ALWAYS = 10,
        STEP_HOLD_STEER = 11,
    };

    float GetTapFrames(BattleAIMemory& memory);              // 0x14008d6c0
    static unsigned int GetButtons(BattleAIMemory& memory);  // 0x14008d730
    int Tap(int steer, Fix16 seconds, BattleAIMemory& memory);   // 0x14008db80
    int Hold(int steer, Fix16 seconds, BattleAIMemory& memory);  // 0x14008e440
    int Steer(Fix16 seconds, BattleAIMemory& memory);        // 0x14008ecb0
    int GetSkillSlot(BattleAIMemory& memory);                // 0x14008efd0
    int CanPress(BattleAIMemory& memory);                    // 0x14008f0b0
    void Press(BattleAIMemory& memory);                      // 0x14008f220

    static int IsInSkill(const Mob* mob);
    static int IsKind(const Mob* mob, int kind);
    static int CanStart(Mob* mob);

    int m_phase08;           // +0x08
    int m_taps0c;            // +0x0c
    int m_started10;         // +0x10, the buttons were pressed
    int m_acted14;           // +0x14, the fighter was in the skill
    Eva::EmVector m_stick20;  // +0x20, a direction by chance
    int m_finished30;        // +0x30
    float m_wait34;          // +0x34, frames out of the skill
    float m_next38;          // +0x38, when to decide again
    int m_released3c;        // +0x3c
};
static_assert(sizeof(AIBehaviorSpecial) == 0x40, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
