#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateDamage : MobStateShareBase
// Vtable: 0x140f6e7d8 (17 virtual slots: [0..15] from MobStateShareBase + [16])
// Size: 0x30 bytes
//
// Core fighter standing hitstun state (MOB_STATE_DAMAGE = 0x13):
// - OnEnter (0x140128650): reverts active transformation if 0x1400d00c0(-1.0f)
//   triggers; if MobGetGuardMoveMode == 0xb sets m_deferredPlay28 = 1, else
//   selects a hitstun BAC via SelectDamageBacId() and plays it.
// - OnUpdate (0x1401286e0): resolves deferred play once mode != 0xb, checks
//   BCM cancel transitions (e.g. Z-vanish / Evasive), and exits via
//   CheckMovementOrIdle(0, 0) once IsCurrentAnimFinished() (or m_deferredPlay28).
// - SelectDamageBacId (0x140128780): decodes the 3x3x4 BDM hit-reaction flag
//   matrix (Mob+0x1df8 adjusted via 0x14011fb50):
//     Vertical zone: bit 0=High (0x6d..0x7b/0xea..0xf0), bit 1=Mid (0x5d..0x6b/
//                    0xe2..0xe8), bit 2=Low (0x7d..0x8b/0xf2..0xf8)
//     Direction:     bit 3=Left, bit 4=Right, bit 5=Back
//     Severity:      allowLight ret (+2), bit 7 (+0), bit 8 (+4), bit 9 (+6)
//   Picks uniformly via Mob::m_random90 (falling back to the 36-entry table at
//   0x140f71930 when no candidates match) and adds +1 when airborne (Mob+0x54 & 0x30).
// ---------------------------------------------------------------------------
class MobShareStateDamage : public MobStateShareBase {
public:
    explicit MobShareStateDamage(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DAMAGE, -1) {
        vf16();
    }

    void OnEnter() override;          // [1]  0x140128650
    int OnUpdate(float dt) override;  // [3]  0x1401286e0
    virtual int vf16();               // [16] shared_vfunc_140029C70

    int SelectDamageBacId();          // 0x140128780

protected:
    int m_deferredPlay28;             // +0x28 1 when BAC playback deferred while mode == 0xb
    int m_pad2c;                      // +0x2c
};
static_assert(sizeof(MobShareStateDamage) == 0x30, "MobShareStateDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
