#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateStageReturningRecovery : public MobStateShareBase {
public:
    explicit MobShareStateStageReturningRecovery(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STAGE_RETURNING_RECOVERY, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140136230
    int OnUpdate(float dt) override;          // [3] 0x1401362c0
    virtual void Reset();                     // [16] 0x140133fa0

private:
    int m_phase28;
    float m_wait2c;      // seconds to lie still before getting up
    float m_duration30;  // length of the return effect, in seconds
    float m_time34;
};
static_assert(sizeof(MobShareStateStageReturningRecovery) == 0x38, "MobShareStateStageReturningRecovery size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
