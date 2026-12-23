#pragma once
#include "Game/Battle/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI, vtable 0x140f68120.
class AIBehaviorFootwork : public IAiBehavior {
public:
    AIBehaviorFootwork();  // 0x140088ef0
    virtual int Update() override;       // 0x140088f20
    virtual int GetId() const override;  // 0x140088f10, a shared body

private:
    int m_unk08;
};
static_assert(sizeof(AIBehaviorFootwork) == 0x10, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
