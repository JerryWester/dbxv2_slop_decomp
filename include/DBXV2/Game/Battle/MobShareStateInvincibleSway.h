#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateInvincibleSway : public MobStateShareBase {
public:
    explicit MobShareStateInvincibleSway(Mob* mob) : MobStateShareBase(mob, MOB_STATE_INVINCIBLE_SWAY, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x14012f130
    int OnUpdate(float dt) override;          // [3] 0x14012f230
    virtual void Reset();                     // [16] 0x14001f580
};
static_assert(sizeof(MobShareStateInvincibleSway) == 0x28, "MobShareStateInvincibleSway size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
