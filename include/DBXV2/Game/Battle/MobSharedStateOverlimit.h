#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobSharedStateOverlimit : public MobStateShareBase {
public:
    explicit MobSharedStateOverlimit(Mob* mob) : MobStateShareBase(mob, MOB_STATE_OVERLIMIT, -1) {}
    void OnEnter() override;                  // [1] 0x140131090
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x14012b9c0
};
static_assert(sizeof(MobSharedStateOverlimit) == 0x28, "MobSharedStateOverlimit size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
