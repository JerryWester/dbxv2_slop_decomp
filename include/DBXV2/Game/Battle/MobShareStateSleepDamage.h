#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateSleepDamage : public MobStateShareBase {
public:
    explicit MobShareStateSleepDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_SLEEP_DAMAGE, -1), m_sleepTime28(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401354d0
    void OnExit() override;                   // [2] 0x140135460
    int OnUpdate(float dt) override;          // [3] 0x1401355e0
    virtual void Reset();                     // [16] 0x1401356e0

private:
    int m_sleepTime28;  // +0x28 16.16 frames left (Mob+0x1df0 seconds)
    int m_waking2c;     // +0x2c the wake-up action has started
};
static_assert(sizeof(MobShareStateSleepDamage) == 0x30, "MobShareStateSleepDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
