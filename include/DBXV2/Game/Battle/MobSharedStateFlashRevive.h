#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobSharedStateFlashRevive : public MobStateShareBase {
public:
    explicit MobSharedStateFlashRevive(Mob* mob) : MobStateShareBase(mob, MOB_STATE_FLASH_REVIVE, -1) {}
    void OnEnter() override;                  // [1] 0x14012b980
    int OnUpdate(float dt) override;          // [3] 0x14012b9c0
};
static_assert(sizeof(MobSharedStateFlashRevive) == 0x28, "MobSharedStateFlashRevive size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
