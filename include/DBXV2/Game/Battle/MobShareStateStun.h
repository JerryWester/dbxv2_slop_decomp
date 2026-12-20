#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateStun
//
// Fighter Dizzy / Heavy-Stamina-Break Stun state (MOB_STATE_STUN = 0x26).
// Vtable: 0x140f6f910 (16 slots; extends MobStateShareBase with 16.16 fixed-
// point stun duration at +0x28). Size: 0x30 bytes.
//
// - BAC progression (ground / air-or-forced-hover):
//     Start: 0x44 / 0x47 -> Loop: 0x45 / 0x48 -> End: 0x46 / 0x49
// - OnEnter queries stun duration (in 16.16 fixed-point frames at 60 FPS)
//   from Mob+0xfb0 (0x140104760) when Mob+0x68 bit 1 is set or from
//   ActionMapper::vf10 (+0x50) otherwise, and plays start BAC 0x44/0x47.
// - OnUpdate ticks m_stateTimer14 during loop BAC 0x45/0x48 until
//   (uint32_t)(m_stateTimer14 * 3932160.0f) >= m_stunDurationFixed28, then
//   plays end BAC 0x46/0x49 and exits via CheckMovementOrIdle(0, 0).
// ---------------------------------------------------------------------------
class MobShareStateStun : public MobStateShareBase {
public:
    explicit MobShareStateStun(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STUN, -1), m_stunDurationFixed28(0) {}

    virtual void OnEnter();          // 0x140136e20 (vtable slot 1)
    virtual int OnUpdate(float dt);  // 0x140136ed0 (vtable slot 3)

public:
    int m_stunDurationFixed28;       // +0x28 (16.16 fixed-point frames at 60 FPS)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
