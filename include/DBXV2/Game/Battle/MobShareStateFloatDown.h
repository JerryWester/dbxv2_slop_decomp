#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateFloatDown : MobStateShareBase, state 0x1f.
// The fighter is knocked up and floats before falling, picking the action from
// the damage type, the side hit and whether the launch delay is over.
class MobShareStateFloatDown : public MobStateShareBase {
public:
    explicit MobShareStateFloatDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_FLOAT_DOWN, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x14012ba20
    int OnUpdate(float dt) override;          // [3] 0x14012bba0
    virtual void Reset();                     // [16] 0x14012bee0

private:
    void PlayFloatAction();                   // 0x14012be00

    uint8_t m_pad28[8];
    Eva::EmVector m_ceilingVel30;   // +0x30 velocity counted while held at the ceiling
    Eva::EmVector m_ceilingDisp40;  // +0x40 distance counted while held at the ceiling
    Eva::EmVector m_delayAccel50;   // +0x50 acceleration while Mob +0x1e38 runs
    Eva::EmVector m_launchAccel60;  // +0x60 acceleration of the launch
    int m_isDelayed70;              // +0x70 1 until Mob +0x1e38 runs out
    int m_isBackHit74;              // +0x74 hit from behind
    int m_ceilingClamped78;         // +0x78 1 once the ceiling zeroed the Y velocity and acceleration
    int m_damageType7c;             // +0x7c damage type of the hit (Mob +0x1d94)
};
static_assert(sizeof(MobShareStateFloatDown) == 0x80, "MobShareStateFloatDown size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
