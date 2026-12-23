#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f67e00.
class AIBehaviorCommonCombo : public IAiBehavior {
public:
    explicit AIBehaviorCommonCombo(int combo);  // 0x1400887c0
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x140088810
    virtual int GetId() const override;  // 0x140088800, a shared body
    virtual int vf03();                  // 0x140088830

private:
    unsigned char m_unk08[0x40];
};
static_assert(sizeof(AIBehaviorCommonCombo) == 0x48, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
