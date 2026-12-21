#pragma once
#include <string>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateStageReturningPrepare : public MobStateShareBase {
public:
    explicit MobShareStateStageReturningPrepare(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STAGE_RETURNING_PREPARE, -1) {
        Reset();
    }
    ~MobShareStateStageReturningPrepare() override {}
    void OnEnter() override;                  // [1] 0x140135ba0
    int OnUpdate(float dt) override;          // [3] 0x140135e00
    virtual void Reset();                     // [16] 0x1401361e0

private:
    int m_area28;              // the area the fighter's team returns to
    std::string m_startName30; // start point there, "GBB_START_nn"
    unsigned int m_fadeColor50;
    float m_fadeOutFrames54;
    float m_fadeInFrames58;
    int m_phase5c;
    int m_changesArea60;       // set when the fighter is in another area
};
static_assert(sizeof(MobShareStateStageReturningPrepare) == 0x68, "MobShareStateStageReturningPrepare size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
