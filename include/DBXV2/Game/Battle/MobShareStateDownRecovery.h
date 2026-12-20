#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateDownRecovery : MobStateShareBase (vtable 0x140f6ea08), state 0x11.
// The fighter recovers from a knockdown: a ground roll in the direction of the
// stick, or a recovery in the air.
class MobShareStateDownRecovery : public MobStateShareBase {
public:
    explicit MobShareStateDownRecovery(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DOWN_RECOVERY, -1) {}

    void OnEnter() override;          // [1] 0x140129760
    int OnUpdate(float dt) override;  // [3] 0x140129c50
};
static_assert(sizeof(MobShareStateDownRecovery) == 0x28, "MobShareStateDownRecovery size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
