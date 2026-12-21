#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateBoostDash : MobStateShareBase
// Vtable: 0x140f717d0 (16 virtual slots: [0..15] from MobStateShareBase)
// Size: 0x230 bytes (16-byte aligned due to EmVector m_dashDir30)
//
// Core fighter Boost Dash / Z-Dash state (MOB_STATE_BOOST_DASH = 0x08):
// - Ctor (0x140122d90) / Dtor (??_G 0x140122e10) / OnExit (0x140122f00):
//   manages dash aura on Mob+0xa00 (0x1401023a0 / 0x1401028a0) and 56 (0x38)
//   trail/SE handles at +0x60..+0x21f (stopped via 0x140361d00(h, 500) and
//   released via 0x140363bf0(h)).
// - vf05 (0x140122fa0, GetTurnBlend): 0.05f in mode 0xc else 0.125f.
// - vf06 (0x140122fd0, GetTurnLimit): 0.0872665f (5 deg) in mode 0xc else
//   0.785398f (45 deg).
// - OnEnter (0x140123000): selects dash start BAC (0x07 normal, 0x0a mode 0xc,
//   0x1c6 mode 0xe glide, 0x2c1 from awoken {0x2bc,0x2c6,0x2c9,0x2cc}), sets
//   5-frame back-dash turn window (0x50000 in 16.16 fixed-point) when dashing
//   opposite a nearby lock-on target, and faces m_dashDir30.
// - OnUpdate (0x140123350): handles BCM cancel / stop-anim exits, guard-dash
//   handoff (0x0b), short-tap directional step cancel (0x0e/0x10/0x12/0x14 or
//   0x2c4/0x2c7/0x2ca/0x2cd with +/-90/180 deg rotation), start->loop transition,
//   stamina drain (GetFrameRateRatio() * 0.16f via Mob::vf79 at +0x278), out-of-
//   stamina/stick-release stop BAC (0x09/0x0c/0x1c8), and homing pitch control.
// ---------------------------------------------------------------------------
class MobShareStateBoostDash : public MobStateShareBase {
public:
    explicit MobShareStateBoostDash(Mob* mob);  // 0x140122d90
    ~MobShareStateBoostDash() override;         // [0] 0x140122e10 (deleting)
    void OnEnter() override;                    // [1] 0x140123000
    void OnExit() override;                     // [2] 0x140122f00
    int OnUpdate(float dt) override;            // [3] 0x140123350
    float GetElapsedTime() override;            // [5] 0x140122fa0 (turn blend rate)
    float vf06() override;                      // [6] 0x140122fd0 (turn angle limit)

private:
    int GetLoopBac();             // 0x140123e50
    int IsStopAction();           // 0x140123eb0
    void UpdateSteering();        // 0x140123f30
    void UpdatePitchInput();      // 0x1401242e0
    void UpdateTrails(float dt);  // 0x1401245e0
    void StopEffects();

protected:
    int m_exitState28;                // +0x28 next state ID recorded before exit (skip aura stop if 0x0b)
    int m_entryBacId2c;               // +0x2c MobAction BAC ID right after base OnEnter
    float m_dashDir30[4];             // +0x30 initial world dash direction (unaligned float4)
    int m_backDashTurn40;             // +0x40 1 while delaying back-dash facing snap
    int m_descend44;                  // +0x44 the descend button is held
    int m_backDashTimer48;            // +0x48 16.16 fixed-point frames (init 0x50000 = 5 frames)
    int m_homingActive4c;             // +0x4c non-zero enables fast turn (0.5f) & pitch tracking
    float m_homingDist50;             // +0x50 distance to the homing target
    float m_pitchScale54;             // +0x54 pitch multiplier when homing
    int m_prevBacId58;                // +0x58 MobAction BAC ID before base OnEnter
    int m_savedAnimSpeed5c;           // +0x5c saved Mob+0x12c8
    void* m_trailHandles60[56];       // +0x60..+0x21f 0x38 trail/SE handles (0x1c0 bytes)
    int m_trailTimer220;              // +0x220 16.16 frames until the next trail sound
    int m_pad224[3];                  // +0x224
};
static_assert(sizeof(MobShareStateBoostDash) == 0x230, "MobShareStateBoostDash size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
