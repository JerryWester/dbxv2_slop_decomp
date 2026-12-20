#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateDamageAir : MobStateShareBase
// Vtable: 0x140f6e868 (17 virtual slots: [0..15] from MobStateShareBase + [16])
// Size: 0x40 bytes
//
// Core fighter airborne hitstun state (MOB_STATE_DAMAGE_AIR = 0x14):
// - OnEnter (0x140128b20): selects airborne hitstun BAC ID from adjusted
//   Mob+0x1df8 flags (0xa4/0xa5 if entering from MOB_STATE_SPIN_DOWN 0x21;
//   0xa1/0xa2/0xa3 otherwise; 5-entry fallback table at 0x140f719c0), handles
//   time-stop release animation speed recovery when previous state is 0x2c/0x2d,
//   sets Mob+0x54 |= 0x1000, selects delayed knockback timer mode from
//   Mob+0x1e38 / Mob+0x1e3c, and caches knockback velocity Mob+0x1aa0.
// - OnUpdate (0x140128d50): releases cached knockback velocity Mob+0x1aa0 and
//   clears Mob+0x5c bit 21 once timer expires, checks BCM cancels, checks
//   ground contact (MobCheckJumpAllowed && Mob+0x1e44 <= 0) -> tech into
//   MOB_STATE_DOWN_RECOVERY (0x11) or land into MOB_STATE_DOWN (0x0f when
//   Mob+0x1df8 bit 23 is set) vs MOB_STATE_BOUND (0x0e ground bounce), or
//   mid-air tech into MOB_STATE_DOWN_RECOVERY (0x11) via CanEnterAction().
// - ResetAirDamageState (vf16, 0x140128e60): resets timer mode/applied flags
//   and zeroes m_savedVel30.
// ---------------------------------------------------------------------------
class MobShareStateDamageAir : public MobStateShareBase {
public:
    explicit MobShareStateDamageAir(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DAMAGE_AIR, -1) {
        ResetAirDamageState();
    }

    void OnEnter() override;              // [1]  0x140128b20
    int OnUpdate(float dt) override;      // [3]  0x140128d50
    virtual void ResetAirDamageState();   // [16] 0x140128e60

protected:
    int m_velTimerMode28;                 // +0x28 1=wait Mob+0x1e38, 0=wait Mob+0x1e3c
    int m_velApplied2c;                   // +0x2c 1 once m_savedVel30 applied to Mob+0x1aa0
    Eva::EmVector m_savedVel30;           // +0x30 cached knockback velocity from Mob+0x1aa0
};
static_assert(sizeof(MobShareStateDamageAir) == 0x40, "MobShareStateDamageAir size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
