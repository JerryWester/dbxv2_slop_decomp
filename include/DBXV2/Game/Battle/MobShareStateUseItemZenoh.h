#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateUseItemZenoh : public MobStateShareBase {
public:
    explicit MobShareStateUseItemZenoh(Mob* mob) : MobStateShareBase(mob, MOB_STATE_USE_ITEM_ZENOH, -1) {}
    void OnEnter() override;                  // [1] 0x140139a60
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140139a00
};
static_assert(sizeof(MobShareStateUseItemZenoh) == 0x28, "MobShareStateUseItemZenoh size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
