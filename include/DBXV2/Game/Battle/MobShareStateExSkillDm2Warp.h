#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateExSkillDm2Warp : public MobStateShareBase {
public:
    explicit MobShareStateExSkillDm2Warp(Mob* mob) : MobStateShareBase(mob, MOB_STATE_EX_SKILL_DM2_WARP, -1) {}
    void OnEnter() override;                  // [1] 0x14012a6a0
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x14012b160
};
static_assert(sizeof(MobShareStateExSkillDm2Warp) == 0x28, "MobShareStateExSkillDm2Warp size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
