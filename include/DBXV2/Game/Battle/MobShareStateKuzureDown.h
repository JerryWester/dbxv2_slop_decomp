#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateKuzureDown : public MobStateShareBase {
public:
    explicit MobShareStateKuzureDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_KUZURE_DOWN, 0xaf) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x140130110
};
static_assert(sizeof(MobShareStateKuzureDown) == 0x28, "MobShareStateKuzureDown size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
