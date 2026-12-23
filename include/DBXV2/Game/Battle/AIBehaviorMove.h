#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f68178.
class AIBehaviorMove : public IAiBehavior {
public:
    AIBehaviorMove();  // 0x140089860
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140089900
    virtual int GetId() const override;  // 0x1400898f0, a shared body

private:
    unsigned char m_unk08[0x98];
};
static_assert(sizeof(AIBehaviorMove) == 0xa0, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
