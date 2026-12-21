#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// Hit by a team ultimate (kurai: taking a hit; GUESS from the name). Ends at once.
class MobShareStateUltCombKurai : public MobStateShareBase {
public:
    explicit MobShareStateUltCombKurai(Mob* mob) : MobStateShareBase(mob, MOB_STATE_ULT_COMB_KURAI, -1) {}
    void OnEnter() override;                  // [1] 0x140130100, shared with KuzureDown
    int OnUpdate(float dt) override;          // [3] 0x140139980
};
static_assert(sizeof(MobShareStateUltCombKurai) == 0x28, "MobShareStateUltCombKurai size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
