#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateSquashDown : public MobStateShareBase {
public:
    explicit MobShareStateSquashDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SQUASH_DOWN, -1) {}
    void OnEnter() override;                  // [1] 0x140135ab0
    int OnUpdate(float dt) override;          // [3] 0x140135b20
};
static_assert(sizeof(MobShareStateSquashDown) == 0x28, "MobShareStateSquashDown size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
