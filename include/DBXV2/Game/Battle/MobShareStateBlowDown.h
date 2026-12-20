#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateBlowDown : MobStateShareBase
// Vtable: 0x140f6e6c0 (17 virtual slots: [0..15] from MobStateShareBase + [16])
// Size: 0x80 bytes
//
// Core fighter knockback launch state (MOB_STATE_BLOW_DOWN = 0x20):
// - OnEnter (0x140122530):
//   * Selects knockback BAC from active BdmSubEntry::m_damageType (Mob+0x1d94)
//     and back-hit flag (0x19 -> 0x115/0x116, 0x1a -> 0x117/0x118,
//     0x1b -> 0x119/0x11a, default -> 0xa8/0xa9); overrides to 0xc3..0xc6
//     when knockback speed < 0.05f, and forces front variant when Mob+0x1df8
//     bit 28 (0x10000000) is set.
//   * Heavy Stamina Break (bdmType == 0x14, prevState != MOB_STATE_STUN 0x26,
//     charaKind != 3): calls MobApplyStaminaBreak(4.0f if stamina > 25% else
//     -1.0f, 0) and records attacker/victim guard-break stats on 0x14157f0b8.
//   * Sets Mob+0x8c = 1 (face opposite velocity) for front knockbacks
//     {0xa8, 0xc3, 0xc4, 0x115, 0x117, 0x119} or 2 otherwise.
// - OnUpdate (0x140122970):
//   * Aligns facing to Mob+0x1a90 knockback velocity on first frame (negated
//     when Mob+0x8c == 1), integrates ceiling-clamped trajectory when near
//     ceiling (0x140279620), checks ground contact -> tech (0x11) / DOWN (0x0f
//     if Mob+0x1df8 bit 23) / BOUND (0x0e), checks wall-splat (0x140118c40 ->
//     MOB_STATE_WALL_DOWN 0x22), and updates body pitch (0x1402792a0 / 0x1400e7950).
// - ResetBlowDownState (vf16, 0x140122d70): resets ceiling/grace/facing fields.
// ---------------------------------------------------------------------------
class MobShareStateBlowDown : public MobStateShareBase {
public:
    explicit MobShareStateBlowDown(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_BLOW_DOWN, -1), m_remoteGroundGrace70(0) {
        ResetBlowDownState();
    }

    void OnEnter() override;             // [1]  0x140122530
    int OnUpdate(float dt) override;     // [3]  0x140122970
    virtual void ResetBlowDownState();   // [16] 0x140122d70

protected:
    int m_ceilingClamped28;              // +0x28 1 once ceiling contact zeroes Y velocity/accel
    int m_pad2c;                         // +0x2c
    Eva::EmVector m_ceilingVel30;        // +0x30 integrated velocity under ceiling clamp
    Eva::EmVector m_ceilingDisp40;       // +0x40 accumulated displacement under ceiling clamp
    Eva::EmVector m_delayAccel50;        // +0x50 {0, Mob+0x1ddc, 0, 0} while Mob+0x1e38 > 0
    Eva::EmVector m_launchAccel60;       // +0x60 saved launch accel from Mob+0x1aa0
    int m_remoteGroundGrace70;           // +0x70 0x80000 (8 frames 16.16) grace for remote Mobs
    int m_facingApplied74;               // +0x74 1 after first-frame velocity facing applied
    int m_pad78[2];                      // +0x78
};
static_assert(sizeof(MobShareStateBlowDown) == 0x80, "MobShareStateBlowDown size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
