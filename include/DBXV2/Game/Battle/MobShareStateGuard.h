#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateGuard : MobStateShareBase
// Vtable: 0x140f6ecc8 (17 virtual slots: [0..15] from MobStateShareBase + [16])
// Size: 0x38 bytes
//
// Core fighter guard state (MOB_STATE_GUARD = 0x09):
// - OnEnter (0x14012c6a0): plays guard-start BAC (0x36/0x39 or 0x2c2/0x2c3)
//   and notifies guard telemetry (0x140178880) unless transitioning directly
//   from GUARD/GUARD_DASH/GUARD_RUN/DAMAGE_GUARD/JUST_GUARD, in which case it
//   jumps straight into guard-loop (0x37/0x3a).
// - OnUpdate (0x14012c780): evaluates BCM cancels, air fall transition (6),
//   guard-dash (0x0b) / guard-run (0x0c) transitions, ki-blast guard-deflect
//   alternating BAC 0x102/0x103 animations driven by Mob+0x1878/0x187c, and
//   local guard start -> loop -> end -> idle/movement progression.
// - ResetDeflectState (vf16, 0x14012ca80): resets ki-blast deflect sub-state.
// ---------------------------------------------------------------------------
class MobShareStateGuard : public MobStateShareBase {
public:
    explicit MobShareStateGuard(Mob* mob) : MobStateShareBase(mob, MOB_STATE_GUARD, -1) {
        ResetDeflectState();
    }

    void OnEnter() override;              // [1]  0x14012c6a0
    int OnUpdate(float dt) override;      // [3]  0x14012c780
    virtual void ResetDeflectState();     // [16] 0x14012ca80

protected:
    int m_deflectPhase28;                 // +0x28 0=ready, 1=playing deflect BAC
    int m_deflectAltToggle2c;             // +0x2c -1 init, toggles 0/1 -> BAC 0x102/0x103
    int m_lastDeflectSeq30;               // +0x30 last observed Mob+0x187c deflect sequence
    int m_deflectBaseBacId34;             // +0x34 base deflect BAC ID (0x102)
};
static_assert(sizeof(MobShareStateGuard) == 0x38, "MobShareStateGuard size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
