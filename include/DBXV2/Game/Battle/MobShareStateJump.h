#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateJump
//
// Fighter jump state (MOB_STATE_JUMP = 0x04).
// Vtable: 0x140f6eef0 (17 slots). Size: 0x40 bytes.
//
// OnEnter picks one of three jumps (neutral, forward, back) and sets the launch
// velocity and gravity from the character's parameters. Each jump has five BAC
// entries: take-off, rise, fall, land start and land. Those start at 0, 5 and
// 0xa in the action table. OnUpdate steps through them. Holding the jump button
// longer than a limit (0.2 s by default) turns the jump into MOB_STATE_RISE.
// ---------------------------------------------------------------------------
class MobShareStateJump : public MobStateShareBase {
public:
    explicit MobShareStateJump(Mob* mob) : MobStateShareBase(mob, MOB_STATE_JUMP, -1) {
        Reset();
    }

    virtual void OnEnter();               // [1]  0x14012f270
    virtual int OnUpdate(float dt);       // [3]  0x14012f8b0
    virtual void OnPostUpdate(float dt);  // [4]  0x14012f880
    virtual void Reset();                 // [16] 0x14012fd30

private:
    __forceinline void Land(int table);
    __forceinline int IsFallBlocked();

    int m_held28;        // +0x28 jump button is held
    int m_fromAir2c;     // +0x2c jumped in the air: lands back at the start height
    int m_direction30;   // +0x30 0 = neutral, 1 = forward, 2 = back
    float m_startY34;    // +0x34
    float m_heldTime38;  // +0x38
    int m_pad3c;         // +0x3c
};
static_assert(sizeof(MobShareStateJump) == 0x40, "MobShareStateJump size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
