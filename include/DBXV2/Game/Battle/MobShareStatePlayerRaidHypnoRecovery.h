#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStatePlayerRaidHypnoRecovery : public MobStateShareBase {
public:
    explicit MobShareStatePlayerRaidHypnoRecovery(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_PLAYER_RAID_HYPNO_RECOVERY, -1) {}
    void OnEnter() override;                  // [1] 0x1401314d0
    void OnExit() override;                   // [2] 0x140131480
    int OnUpdate(float dt) override;          // [3] 0x140131510
};
static_assert(sizeof(MobShareStatePlayerRaidHypnoRecovery) == 0x28, "MobShareStatePlayerRaidHypnoRecovery size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
