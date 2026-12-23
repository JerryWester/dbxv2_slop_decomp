#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// Gives the input for one action or a row of blows of Cell Max (RTTI, vtable
// 0x140f67d90). GUESS: the names of the members.
class AIBehaviorCellMax : public IAiBehavior {
public:
    AIBehaviorCellMax() : m_pressed(0), m_step(0) {}
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x1400882b0
    virtual int GetId() const override { return 8; }  // 0x140087030

private:
    int IsFree(BattleAIMemory& memory);                 // 0x140088530
    int Combo(Fix16 seconds, BattleAIMemory& memory);  // 0x140088570

    int m_pressed;  // +0x08, the input of the order was given
    int m_step;     // +0x0c, of the row of blows
};
static_assert(sizeof(AIBehaviorCellMax) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
