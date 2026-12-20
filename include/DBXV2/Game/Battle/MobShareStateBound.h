#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateBound : MobStateShareBase (vtable 0x140f6e750), state 0x0e.
// The fighter bounces off the ground after a launch, then lies down.
class MobShareStateBound : public MobStateShareBase {
public:
    explicit MobShareStateBound(Mob* mob) : MobStateShareBase(mob, MOB_STATE_BOUND, -1) {}

    void OnEnter() override;          // [1] 0x1401247b0
    int OnUpdate(float dt) override;  // [3] 0x140124920

private:
    // Breaks the ground and raises dust under the fighter (GUESS: name).
    void SpawnGroundImpact();         // 0x1401249f0
};
static_assert(sizeof(MobShareStateBound) == 0x28, "MobShareStateBound size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
