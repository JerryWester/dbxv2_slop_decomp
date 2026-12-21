#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateHypnoRecovery : public MobStateShareBase {
public:
    explicit MobShareStateHypnoRecovery(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HYPNO_RECOVERY, -1) {}
    void OnEnter() override;                  // [1] 0x14012ef90
    void OnExit() override;                   // [2] 0x14012ef40
    int OnUpdate(float dt) override;          // [3] 0x14012efd0
};
static_assert(sizeof(MobShareStateHypnoRecovery) == 0x28, "MobShareStateHypnoRecovery size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
