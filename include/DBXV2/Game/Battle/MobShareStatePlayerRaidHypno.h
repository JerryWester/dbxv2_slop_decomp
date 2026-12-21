#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStatePlayerRaidHypno : public MobStateShareBase {
public:
    explicit MobShareStatePlayerRaidHypno(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_PLAYER_RAID_HYPNO, -1) {}
    void OnEnter() override;                  // [1] 0x1401313d0
    void OnExit() override;                   // [2] 0x14012edb0
    int OnUpdate(float dt) override;          // [3] 0x140131420
};
static_assert(sizeof(MobShareStatePlayerRaidHypno) == 0x28, "MobShareStatePlayerRaidHypno size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
