#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateShockDamage : public MobStateShareBase {
public:
    explicit MobShareStateShockDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_SHOCK_DAMAGE, -1), m_shockTime28(0) {}
    void OnEnter() override;                  // [1] 0x140133530
    void OnExit() override;                   // [2] 0x1401334d0
    int OnUpdate(float dt) override;          // [3] 0x140133600

private:
    int m_shockTime28;  // +0x28 16.16 frames left in the shock
};
static_assert(sizeof(MobShareStateShockDamage) == 0x30, "MobShareStateShockDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
