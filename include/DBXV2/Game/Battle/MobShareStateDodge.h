#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateDodge
//
// Automatic dodge (MOB_STATE_DODGE = 0x0a). Vtable: 0x140f6ed58.
// OnEnter plays one of the three dodge actions (BAC 0x1c2 to 0x1c4) at random.
// The state ends when that action ends or is replaced.
// ---------------------------------------------------------------------------
class MobShareStateDodge : public MobStateShareBase {
public:
    explicit MobShareStateDodge(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DODGE, -1) {}

    virtual void OnEnter();          // [1] 0x140129050
    virtual int OnUpdate(float dt);  // [3] 0x1401290a0
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
