#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateGuardBreak : MobStateShareBase
// Vtable: 0x140f6ede0 (16 virtual slots: [0..15] from MobStateShareBase;
//         slot [3] OnUpdate is ICF-folded shared_vfunc_14012B160)
// Size: 0x28 bytes
//
// Core fighter stamina-break state (MOB_STATE_GUARD_BREAK = 0x16):
// - OnEnter (0x14012caa0): spawns Guard-Break shatter VFX (ID 0x22) at Mob
//   center pos, triggers camera shake/screen effect (ID 0x2a, split-screen
//   routed via GameRenderPassStateMgr::GetRenderingScreenNum), plays SE 0x44,
//   credits attacker (Mob+0x1e20) & victim guard-break stats (0x14157f0b8),
//   triggers battle voice event 0x22, applies Giant (charaKind==3) or normal
//   stamina-break/awoken-revert penalty (-1.0f), and plays BAC 0x42 (ground) /
//   0x43 (air) or Awoken slot-8 base + 0x0a/0x0b when Mob+0x60 bit 1 is set.
// ---------------------------------------------------------------------------
class MobShareStateGuardBreak : public MobStateShareBase {
public:
    explicit MobShareStateGuardBreak(Mob* mob) : MobStateShareBase(mob, MOB_STATE_GUARD_BREAK, -1) {}

    int OnUpdate(float dt) override;  // [3] 0x14012b160 (folded)
    void OnEnter() override;  // [1] 0x14012caa0
};
static_assert(sizeof(MobShareStateGuardBreak) == 0x28, "MobShareStateGuardBreak size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
