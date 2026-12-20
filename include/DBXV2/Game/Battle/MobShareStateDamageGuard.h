#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateDamageGuard : MobStateShareBase
// Vtable: 0x140f6e8f8 (16 virtual slots: [0..15] from MobStateShareBase)
// Size: 0x28 bytes
//
// Core fighter blockstun state (MOB_STATE_DAMAGE_GUARD = 0x15):
// - OnEnter (0x140128e80): adjusts pending damage reaction flags (Mob+0x1df8)
//   via 0x14011fb50, selects blockstun BAC ID by bit 8 (0x3e/0x3f medium),
//   bit 9 (0x40/0x41 heavy), or default (0x3c/0x3d light) with +1 if airborne
//   (Mob+0x54 & 0x30), maps through ActionMapper::ResolveBacId (slot 6), and
//   plays the blockstun BAC.
// - OnUpdate (0x140128f50): checks BCM cancel transitions (e.g., Evasive),
//   then once IsCurrentAnimFinished() returns true, exits via
//   CheckMovementOrIdle(0, 0) for local Mobs or MOB_STATE_GUARD (9) otherwise.
// ---------------------------------------------------------------------------
class MobShareStateDamageGuard : public MobStateShareBase {
public:
    explicit MobShareStateDamageGuard(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DAMAGE_GUARD, -1) {}

    void OnEnter() override;          // [1] 0x140128e80
    int OnUpdate(float dt) override;  // [3] 0x140128f50
};
static_assert(sizeof(MobShareStateDamageGuard) == 0x28, "MobShareStateDamageGuard size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
