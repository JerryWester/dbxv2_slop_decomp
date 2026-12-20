#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateRise
//
// Fighter Air Ascend / Rise state (MOB_STATE_RISE = 0x05).
// Vtable: 0x140f6f1a0 (16 slots; inherits MobStateShareBase with no extra
// fields). Size: 0x28 bytes.
//
// - OnEnter calls MobSetAirborne (0x1400da800), plays ascend BAC 0x15, and
//   triggers ascend SE 0x57 (mode 2).
// - OnExit stops SE 0x58 via MobSoundStop (0x1401173e0) and plays SE 0x5b.
// - OnUpdate checks CheckCancelTransition, CanEnterFall (-> MOB_STATE_FALL),
//   and for local Mobs holds ascend while altitude above ground
//   (pos.y - groundY) is within [0.75, 1.25) or Command::vf15 (vtable +0x78,
//   ascend button) is held; otherwise returns CheckMovementOrIdle(0, 0), or
//   MOB_STATE_RUN on stick tilt.
// ---------------------------------------------------------------------------
class MobShareStateRise : public MobStateShareBase {
public:
    explicit MobShareStateRise(Mob* mob) : MobStateShareBase(mob, MOB_STATE_RISE, -1) {}

    virtual void OnEnter();          // 0x140131e00 (vtable slot 1)
    virtual void OnExit();           // 0x140131dc0 (vtable slot 2)
    virtual int OnUpdate(float dt);  // 0x140131e70 (vtable slot 3)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
