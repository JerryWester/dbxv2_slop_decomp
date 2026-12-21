#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateSuiteHeight : public MobStateShareBase {
public:
    explicit MobShareStateSuiteHeight(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SUITE_HEIGHT, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140137060
    void OnExit() override;                   // [2] 0x140137010
    int OnUpdate(float dt) override;          // [3] 0x140137140
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_descending28;  // +0x28 0 while rising to a higher target
    int m_value2c;
};
static_assert(sizeof(MobShareStateSuiteHeight) == 0x30, "MobShareStateSuiteHeight size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
