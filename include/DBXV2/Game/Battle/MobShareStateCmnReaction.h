#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateCmnReaction : public MobStateShareBase {
public:
    explicit MobShareStateCmnReaction(Mob* mob) : MobStateShareBase(mob, MOB_STATE_CMN_REACTION, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140124ce0
    int OnUpdate(float dt) override;          // [3] 0x140124e00
    virtual void Reset();                     // [16] 0x140124ee0

private:
    int m_knockedOut28;  // +0x28 out of health when the state started
    int m_falls2c;       // +0x2c the reaction (action 0xc2) ends on the ground
};
static_assert(sizeof(MobShareStateCmnReaction) == 0x30, "MobShareStateCmnReaction size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
