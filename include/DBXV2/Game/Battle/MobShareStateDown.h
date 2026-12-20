#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateDown
//
// Fighter Knockdown state (MOB_STATE_DOWN = 0x0f).
// Vtable: 0x140f6e980 (16 slots; inherits MobStateShareBase with no extra
// fields). Size: 0x28 bytes.
//
// - OnEnter selects knockdown BAC from the 12-entry table at 0x140f719d8:
//     idx = (Mob+0x8c == 2 ? 1 : 0)                        // face-down
//         + ((MobGetStatusFlags & 0x10) ? 2 :
//            ((Mob+0x1df8 & 0x800000) ? 4 : 0))            // hover / hard
//         + (Mob::vf62 IsBossGuardBroken ? 6 : 0)          // boss-broken
//   Table: { 0x51, 0x52, 0xc8, 0xc9, 0x2ee, 0x2ef,
//            0xdc, 0xdd, 0xde, 0xdf, 0x2f0, 0x2f1 }
//   Plays the BAC unless arriving from MOB_STATE_CMN_REACTION (0x2e), and
//   arms minimum knockdown timer m_stateTimer14 = 1/6 s (10 frames, 0x3e2aaaab).
// - OnUpdate checks CheckCancelTransition, then once BDM knockdown timer
//   (Mob+0x1e40) <= 0 allows instant tech via CanEnterAction ->
//   MOB_STATE_DOWN_RECOVERY (0x11) or auto-wakeup via MOB_STATE_WAKEUP (0x10)
//   once m_stateTimer14 <= 0 (gated by ActionMapper::vf09 when boss-broken).
// ---------------------------------------------------------------------------
class MobShareStateDown : public MobStateShareBase {
public:
    explicit MobShareStateDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DOWN, -1) {}

    virtual void OnEnter();          // 0x1401295b0 (vtable slot 1)
    virtual int OnUpdate(float dt);  // 0x140129670 (vtable slot 3)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
