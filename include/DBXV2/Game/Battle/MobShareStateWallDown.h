#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateWallDown : public MobStateShareBase {
public:
    explicit MobShareStateWallDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_WALL_DOWN, -1) {}
    void OnEnter() override;                  // [1] 0x14013a090
    int OnUpdate(float dt) override;          // [3] 0x14013a290
    void OnPostUpdate(float dt) override;     // [4] 0x14013a1a0
};
static_assert(sizeof(MobShareStateWallDown) == 0x28, "MobShareStateWallDown size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
