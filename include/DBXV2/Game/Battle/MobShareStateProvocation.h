#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateProvocation : public MobStateShareBase {
public:
    explicit MobShareStateProvocation(Mob* mob) : MobStateShareBase(mob, MOB_STATE_PROVOCATION, -1) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x140131610
};
static_assert(sizeof(MobShareStateProvocation) == 0x28, "MobShareStateProvocation size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
