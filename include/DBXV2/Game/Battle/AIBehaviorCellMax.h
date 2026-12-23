#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f67d90.
class AIBehaviorCellMax : public IAiBehavior {
public:
    AIBehaviorCellMax() : m_unk08(0), m_unk0c(0) {}
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x1400882b0
    virtual int GetId() const override { return 8; }  // 0x140087030

private:
    int m_unk08;
    int m_unk0c;
};
static_assert(sizeof(AIBehaviorCellMax) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
