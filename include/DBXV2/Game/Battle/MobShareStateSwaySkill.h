#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateSwaySkill : public MobStateShareBase {
public:
    explicit MobShareStateSwaySkill(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY_SKILL, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401379e0
    int OnUpdate(float dt) override;          // [3] 0x14012f230
    virtual void Reset();                     // [16] 0x14001f580
};
static_assert(sizeof(MobShareStateSwaySkill) == 0x28, "MobShareStateSwaySkill size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
