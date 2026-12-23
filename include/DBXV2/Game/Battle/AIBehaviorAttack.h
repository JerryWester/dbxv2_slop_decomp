#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// Presses the buttons for the attacks and transformations that the AI chose (RTTI,
// vtable 0x140f67db0). GUESS: the names of the methods and members.
class AIBehaviorAttack : public IAiBehavior {
public:
    AIBehaviorAttack();  // 0x1400873c0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x1400873e0
    virtual int GetId() const override;  // 0x14001f590, a shared body

private:
    int AwakenOnce(BattleAIMemory& memory);
    int HoldGuard(Fix16 seconds, BattleAIMemory& memory);
    int StepAttack(BattleAIMemory& memory);
    int JumpAttack(Fix16 seconds, BattleAIMemory& memory);
    int Overlimit(BattleAIMemory& memory);
    int ChargeAttack(Fix16 seconds, BattleAIMemory& memory);  // 0x140087bd0
    int ThrowCombo(Fix16 seconds, BattleAIMemory& memory);    // 0x140087dc0

    int m_step;  // +0x08, of an order that takes several updates
};
static_assert(sizeof(AIBehaviorAttack) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
