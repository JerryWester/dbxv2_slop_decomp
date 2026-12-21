#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateWaitSsp : public MobStateShareBase {
public:
    explicit MobShareStateWaitSsp(Mob* mob) : MobStateShareBase(mob, MOB_STATE_WAIT_SSP, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140139ad0
    int OnUpdate(float dt) override;          // [3] 0x140139b30
    virtual void Reset();                     // [16] 0x140139c30

private:
    int m_isCaster28;  // +0x28 flag 0x4000000 at Mob+0x54 (GUESS: name)
    int m_bacId2c;     // +0x2c action from Mob+0x22dc
};
static_assert(sizeof(MobShareStateWaitSsp) == 0x30, "MobShareStateWaitSsp size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
