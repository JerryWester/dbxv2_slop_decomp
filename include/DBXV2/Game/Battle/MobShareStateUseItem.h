#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateUseItem : public MobStateShareBase {
public:
    explicit MobShareStateUseItem(Mob* mob) : MobStateShareBase(mob, MOB_STATE_USE_ITEM, -1) {}
    void OnEnter() override;                  // [1] 0x140139990
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140139a00
};
static_assert(sizeof(MobShareStateUseItem) == 0x28, "MobShareStateUseItem size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
