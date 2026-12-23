#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// Gives the input for one action of a great ape and waits for its end (RTTI,
// vtable 0x140f67d50).
class AIBehaviorGrateApe : public IAiBehavior {
public:
    AIBehaviorGrateApe() : m_pressed(0) {}
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140089520
    virtual int GetId() const override { return 4; }  // 0x140087040

private:
    int m_pressed;  // +0x08, the input of the order was given
};
static_assert(sizeof(AIBehaviorGrateApe) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
