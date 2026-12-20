#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateFall
//
// Fighter Descend / Fall state (MOB_STATE_FALL = 0x06).
// Vtable: 0x140f6ea90 (16 slots; inherits MobStateShareBase with no extra
// fields). Size: 0x28 bytes.
//
// - OnEnter zeroes pitch, plays descend BAC 0x17, and triggers descend SE 0x58.
// - OnUpdate checks BCM cancel transitions, releases to CheckMovementOrIdle
//   when the descend input (Command::vf17, vtable +0x88) is released or
//   switches to MOB_STATE_RUN on stick tilt, checks landing anim completion
//   (table 4), and upon ground contact either enters MOB_STATE_SHOOTING_FW
//   (when in mode 0x0b or forced-hover status & 0x10) or calls MobSetGrounded
//   and plays landing BAC (table 4) + landing SE 0x5b.
// ---------------------------------------------------------------------------
class MobShareStateFall : public MobStateShareBase {
public:
    explicit MobShareStateFall(Mob* mob) : MobStateShareBase(mob, MOB_STATE_FALL, -1) {}

    virtual void OnExit();           // 0x14012b760 (vtable slot 2)
    virtual void OnEnter();          // 0x14012b780 (vtable slot 1)
    virtual int OnUpdate(float dt);  // 0x14012b7f0 (vtable slot 3)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
