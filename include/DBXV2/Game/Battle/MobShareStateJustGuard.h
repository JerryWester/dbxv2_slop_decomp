#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateJustGuard : MobStateShareBase
// Vtable: 0x140f70008 (16 virtual slots: [0..15] from MobStateShareBase)
// Size: 0x30 bytes
//
// Core fighter Perfect Block (Just Guard) state (MOB_STATE_JUST_GUARD = 0x3f):
// - OnEnter (0x14012fd70): spawns Just Guard flash VFX (ID 0x20) & ring VFX
//   (ID 0x244) at Mob center pos, plays SE 0x35, records Just Guard telemetry
//   on 0x14157f0b8 when Mob+0x1e20 (attacker) is non-null, triggers 0x1400d9910,
//   sets invulnerability flag Mob+0x78 |= 0x100, applies 4.0f flash/hitstop
//   (0x1400d5390), sets Mob+0x1e98 grace timer to 20.0f (local) or 25.0f
//   (remote), and for local Mobs awards +100.0f Ki (1 full bar, 0x1400c0c90),
//   plays guard-loop BAC, and starts a 4-frame (0x40000 in 16.16 fixed-point
//   frames at 60 FPS) freeze timer.
// - OnExit (0x14012fd50): clears Just Guard flag (unclaimed leaf).
// - OnUpdate (0x14012fff0): decrements m_freezeTimer28 by dt * 60 * 65536;
//   when <= 0, returns MOB_STATE_GUARD (9) if guard is held (Command::vf09),
//   otherwise CheckMovementOrIdle(0, 0).
// ---------------------------------------------------------------------------
class MobShareStateJustGuard : public MobStateShareBase {
public:
    explicit MobShareStateJustGuard(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_JUST_GUARD, -1), m_freezeTimer28(0) {}

    void OnExit() override;           // [2] 0x14012fd50
    void OnEnter() override;          // [1] 0x14012fd70
    int OnUpdate(float dt) override;  // [3] 0x14012fff0

protected:
    int m_freezeTimer28;              // +0x28 16.16 fixed-point frames (init 0x40000 = 4 frames)
    int m_pad2c;                      // +0x2c
};
static_assert(sizeof(MobShareStateJustGuard) == 0x30, "MobShareStateJustGuard size");

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateJustGuardDamage : MobStateShareBase
// Vtable: 0x140f70090 (16 virtual slots: [0..15] from MobStateShareBase)
// Size: 0x38 bytes
//
// Attacker stagger state after being Perfect-Blocked (MOB_STATE_JUST_GUARD_DAMAGE = 0x40):
// - OnEnter (0x14012ffb0): enters phase 0 with a 20-frame (0x140000 in 16.16
//   fixed-point) hitstop freeze, saving and zeroing Mob+0x12c8 (MobAction+0xf8
//   animation time-scale).
// - OnUpdate (0x140130070): phase 0 counts down m_hitstopTimer2c (dt * 60 *
//   65536), restoring Mob+0x12c8 and entering phase 1 when <= 0; phase 1 waits
//   for MobAction::IsCurrentAnimFinished() and exits via CheckMovementOrIdle.
// ---------------------------------------------------------------------------
class MobShareStateJustGuardDamage : public MobStateShareBase {
public:
    explicit MobShareStateJustGuardDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_JUST_GUARD_DAMAGE, -1), m_phase28(0), m_hitstopTimer2c(0), m_savedAnimSpeed30(0) {}

    void OnEnter() override;          // [1] 0x14012ffb0
    int OnUpdate(float dt) override;  // [3] 0x140130070

protected:
    int m_phase28;                    // +0x28 0=hitstop freeze, 1=wait for anim end
    int m_hitstopTimer2c;             // +0x2c 16.16 fixed-point frames (init 0x140000 = 20 frames)
    int m_savedAnimSpeed30;           // +0x30 saved Mob+0x12c8 (MobAction+0xf8)
    int m_pad34;                      // +0x34
};
static_assert(sizeof(MobShareStateJustGuardDamage) == 0x38, "MobShareStateJustGuardDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
