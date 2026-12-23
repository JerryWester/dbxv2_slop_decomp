#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// The great ape. RTTI, vtable 0x140f67d50.
class AIBehaviorGrateApe : public IAiBehavior {
public:
    AIBehaviorGrateApe() : m_unk08(0) {}
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140089520
    virtual int GetId() const override { return 4; }  // 0x140087040

private:
    int m_unk08;
};
static_assert(sizeof(AIBehaviorGrateApe) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
