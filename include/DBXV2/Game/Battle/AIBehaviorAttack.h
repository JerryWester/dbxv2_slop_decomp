#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f67db0.
class AIBehaviorAttack : public IAiBehavior {
public:
    AIBehaviorAttack();  // 0x1400873c0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x1400873e0
    virtual int GetId() const override;  // 0x14001f590, a shared body

private:
    int m_unk08;
};
static_assert(sizeof(AIBehaviorAttack) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
