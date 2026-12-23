#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f68220.
class AIBehaviorQuest : public IAiBehavior {
public:
    AIBehaviorQuest();  // 0x14008bcd0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x14008bd20
    virtual int GetId() const override;  // 0x14008bd10, a shared body

private:
    unsigned char m_unk08[0x38];
};
static_assert(sizeof(AIBehaviorQuest) == 0x40, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
