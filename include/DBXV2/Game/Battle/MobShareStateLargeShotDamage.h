#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateLargeShotDamage : public MobStateShareBase {
public:
    explicit MobShareStateLargeShotDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_LARGE_SHOT_DAMAGE, -1) {}
    void OnEnter() override;                  // [1] 0x1401301e0
    void OnExit() override;                   // [2] 0x140130190
    int OnUpdate(float dt) override;          // [3] 0x140130270
};
static_assert(sizeof(MobShareStateLargeShotDamage) == 0x28, "MobShareStateLargeShotDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
