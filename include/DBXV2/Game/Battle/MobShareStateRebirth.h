#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateRebirth : public MobStateShareBase {
public:
    explicit MobShareStateRebirth(Mob* mob) : MobStateShareBase(mob, MOB_STATE_REBIRTH, -1) {}
    void OnEnter() override;                  // [1] 0x140131660
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140129030
};
static_assert(sizeof(MobShareStateRebirth) == 0x28, "MobShareStateRebirth size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
