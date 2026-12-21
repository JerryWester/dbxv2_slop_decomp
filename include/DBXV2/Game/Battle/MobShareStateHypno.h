#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateHypno : public MobStateShareBase {
public:
    explicit MobShareStateHypno(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HYPNO, -1) {}
    void OnEnter() override;                  // [1] 0x14012ec10
    int OnUpdate(float dt) override;          // [3] 0x14012ecb0
};
static_assert(sizeof(MobShareStateHypno) == 0x28, "MobShareStateHypno size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
