#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateWakeup
//
// Fighter Wakeup state (MOB_STATE_WAKEUP = 0x10).
// Vtable: 0x140f6fc50 (16 slots; inherits MobStateShareBase with no extra
// fields). Size: 0x28 bytes.
//
// - OnEnter notifies boss-wakeup events (0x1401793e0 / 0x1401794a0) to nearby
//   Mobs of its own side that aim at it (0..13 within Mob+0x1a4 distSq) when boss guard-
//   broken, then plays wakeup BAC:
//     face-up (Mob+0x8c == 1): 0x53 (ground) / 0xca (forced hover)
//     face-down (otherwise):   0x54 (ground) / 0xcb (forced hover)
// - OnUpdate checks CheckCancelTransition, waits for IsCurrentAnimFinished:
//   - If boss guard-broken and ActionMapper::vf09 returns non-zero next state:
//     calls Mob::vf60 (+0x1e0), copies the 0x340-byte MobStatusBlock (Mob+0xb0),
//     refills stamina (+0xbc = +0xc0 = Mob+0x170), restores boss HP (+0x50 =
//     min(maxHp, maxHp * pct * 0.01f) or maxHp * 0.2f), normalizes via
//     0x1401184e0, writes back Mob+0xb0, and returns that state.
//   - Otherwise transitions to MOB_STATE_STUN (0x26) if last BDM damage type
//     at Mob+0x1d94 == 0x14 (Heavy Stamina Break) or (Mob+0x6c & 2 &&
//     Mob+0x68 & 2), else clears Mob+0x68 bit 1 (when Mob+0x6c & 2 == 0) and
//     exits via CheckMovementOrIdle(0, 0).
// ---------------------------------------------------------------------------
class MobShareStateWakeup : public MobStateShareBase {
public:
    explicit MobShareStateWakeup(Mob* mob) : MobStateShareBase(mob, MOB_STATE_WAKEUP, -1) {}

    virtual void OnEnter();          // 0x140139c40 (vtable slot 1)
    virtual int OnUpdate(float dt);  // 0x140139dc0 (vtable slot 3)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
