#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateParalysisDamage : public MobStateShareBase {
public:
    explicit MobShareStateParalysisDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_PARALYSIS_DAMAGE, -1), m_paralysisTime28(0) {}
    void OnEnter() override;                  // [1] 0x140131210
    void OnExit() override;                   // [2] 0x1401311a0
    int OnUpdate(float dt) override;          // [3] 0x1401312d0

private:
    int m_paralysisTime28;  // +0x28 16.16 frames left (Mob+0x1df0 seconds)
};
static_assert(sizeof(MobShareStateParalysisDamage) == 0x30, "MobShareStateParalysisDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
