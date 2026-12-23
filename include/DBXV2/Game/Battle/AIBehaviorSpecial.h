#pragma once
#include "Game/Battle/IAiBehavior.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f67d70.
class AIBehaviorSpecial : public IAiBehavior {
public:
    AIBehaviorSpecial()
        : m_unk08(nullptr), m_unk10(nullptr), m_unk20(Eva::EmMathConst::vZero), m_unk30(nullptr), m_unk38(nullptr) {}
    virtual int Update(Fix16 seconds, BattleAIMemory& memory) override;  // 0x14008d830
    virtual int GetId() const override { return 7; }  // 0x140087050

private:
    void* m_unk08;
    void* m_unk10;
    Eva::EmVector m_unk20;
    void* m_unk30;
    void* m_unk38;
};
static_assert(sizeof(AIBehaviorSpecial) == 0x40, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
