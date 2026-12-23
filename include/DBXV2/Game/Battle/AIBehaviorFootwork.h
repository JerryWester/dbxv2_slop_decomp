#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// Moves around the target with the stick, or presses single buttons (RTTI,
// vtable 0x140f68120).
class AIBehaviorFootwork : public IAiBehavior {
public:
    AIBehaviorFootwork();  // 0x140088ef0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140088f20
    virtual int GetId() const override { return 3; }  // 0x140088f10, a shared body (unit WaitInstall)

private:
    enum Way { WAY_NONE, WAY_RIGHT, WAY_LEFT, WAY_FORWARD, WAY_BACK };

    int Press(Fix16 seconds, BattleAIMemory& memory);  // only expanded
    int Walk(Fix16 seconds, BattleAIMemory& memory);  // 0x140089080

    int m_unk08;
    int m_way;  // +0x0c
};
static_assert(sizeof(AIBehaviorFootwork) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
