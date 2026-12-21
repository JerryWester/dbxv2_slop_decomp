#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateEvent : public MobStateShareBase {
public:
    explicit MobShareStateEvent(Mob* mob) : MobStateShareBase(mob, MOB_STATE_EVENT, -1) {}
    void OnEnter() override;                  // [1] 0x140129d10
    int OnUpdate(float dt) override;          // [3] 0x140129d90
};
static_assert(sizeof(MobShareStateEvent) == 0x28, "MobShareStateEvent size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
