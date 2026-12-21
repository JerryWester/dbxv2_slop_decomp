#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateDead : public MobStateShareBase {
public:
    explicit MobShareStateDead(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DEAD, -1) {}
    void OnEnter() override;                  // [1] 0x140128fe0
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140129030
};
static_assert(sizeof(MobShareStateDead) == 0x28, "MobShareStateDead size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
