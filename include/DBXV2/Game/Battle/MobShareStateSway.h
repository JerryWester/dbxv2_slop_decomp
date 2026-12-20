#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateSway
//
// Sway, the parry that deflects a blow (MOB_STATE_SWAY = 0x19).
// Vtable: 0x140f704e0 (17 slots).
//
// OnEnter plays one of four actions (BAC 0x104 to 0x107), picked by the side of
// the blow and then at random. A sway that follows another one always uses the
// other action of the pair. The fighter then pays the stamina cost and gains
// ki. If the cost breaks the fighter's stamina, the next state is
// MOB_STATE_GUARD_BREAK.
// ---------------------------------------------------------------------------
class MobShareStateSway : public MobStateShareBase {
public:
    explicit MobShareStateSway(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY, -1) {
        Reset();
    }

    virtual void OnEnter();          // [1]  0x140137360
    virtual int OnUpdate(float dt);  // [3]  0x140137520
    virtual void Reset();            // [16] 0x140029c70 (folded)

private:
    int m_guardBroken28;  // +0x28
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
