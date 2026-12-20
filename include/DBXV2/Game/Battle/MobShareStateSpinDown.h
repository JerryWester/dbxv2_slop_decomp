#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateSpinDown : MobStateShareBase, state 0x21.
// The fighter is launched spinning, like MobShareStateBlowDown but without the
// wall and pitch handling.
class MobShareStateSpinDown : public MobStateShareBase {
public:
    explicit MobShareStateSpinDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SPIN_DOWN, -1), m_remoteGroundGrace70(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401356f0
    int OnUpdate(float dt) override;          // [3] 0x140135890
    virtual void Reset();                     // [16] 0x140029c70

protected:
    int m_ceilingClamped28;         // +0x28 1 once the ceiling zeroed the Y velocity and acceleration
    int m_pad2c;
    Eva::EmVector m_ceilingVel30;   // +0x30 velocity counted while held at the ceiling
    Eva::EmVector m_ceilingDisp40;  // +0x40 distance counted while held at the ceiling
    Eva::EmVector m_delayAccel50;   // +0x50 acceleration while Mob +0x1e38 runs
    Eva::EmVector m_launchAccel60;  // +0x60 acceleration of the launch
    int m_remoteGroundGrace70;      // +0x70 remote fighters skip the ground test for 8 frames (16.16)
    int m_pad74[3];
};
static_assert(sizeof(MobShareStateSpinDown) == 0x80, "MobShareStateSpinDown size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
