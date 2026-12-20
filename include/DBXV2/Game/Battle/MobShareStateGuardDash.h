#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateGuardDash : MobStateShareBase, state 0x0b.
// Dash out of guard movement (actions 0x64-0x66). Same layout as MobShareStateBoostDash.
class MobShareStateGuardDash : public MobStateShareBase {
public:
    explicit MobShareStateGuardDash(Mob* mob);  // 0x14012cd70
    ~MobShareStateGuardDash() override;
    void OnEnter() override;                  // [1] 0x14012cf40
    void OnExit() override;                   // [2] 0x14012ceb0
    int OnUpdate(float dt) override;          // [3] 0x14012d210
    float GetElapsedTime() override;          // [5] 0x14011b7e0 (shared "return 0.125f")
    float vf06() override;                    // [6] 0x14012cf30

private:
    void UpdateTrails(float dt);  // 0x14012dc00
    void UpdateSteering();        // 0x14012d6b0
    void UpdatePitchInput();      // 0x14012da40
    void StopEffects();

    int m_exitState28;            // +0x28 state returned on the way out (aura kept for BoostDash)
    int m_pad2c;                  // +0x2c
    float m_dashDir30[4];         // +0x30 stick direction at entry (unaligned)
    int m_backDashTurn40;         // +0x40 1 while the turn to a back dash waits
    int m_pad44;                  // +0x44
    int m_backDashTimer48;        // +0x48 16.16 frames (0x50000 = 5 frames)
    int m_homingActive4c;         // +0x4c the target is inside the homing cone
    float m_homingDist50;         // +0x50 distance to the target
    float m_pitchScale54;         // +0x54 how much of the target's pitch is followed
    int m_prevBac58;              // +0x58
    float m_savedAnimSpeed5c;     // +0x5c
    void* m_trails60[56];         // +0x60 Sound::Handle per dash trail cue
    int m_trailTimer220;          // +0x220 16.16 frames until the next cue
    int m_pad224[3];              // +0x224
};
static_assert(sizeof(MobShareStateGuardDash) == 0x230, "MobShareStateGuardDash size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
