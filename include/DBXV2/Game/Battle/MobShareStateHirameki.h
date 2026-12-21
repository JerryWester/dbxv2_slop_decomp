#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateHirameki : public MobStateShareBase {
public:
    explicit MobShareStateHirameki(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HIRAMEKI, -1) {}
    void OnEnter() override;                  // [1] 0x14012eb00
    int OnUpdate(float dt) override;          // [3] 0x14012eb60
};
static_assert(sizeof(MobShareStateHirameki) == 0x28, "MobShareStateHirameki size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
