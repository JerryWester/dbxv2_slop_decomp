#include "Game/Battle/MobShareStateUltCombKurai.h"

namespace XG {
namespace Game {
namespace Battle {

// Folded with MobShareStateKuzureDown::OnEnter at 0x140130100.
void MobShareStateUltCombKurai::OnEnter() {
    MobStateShareBase::OnEnter();
}

// 0x140139980
int MobShareStateUltCombKurai::OnUpdate(float dt) {
    return CheckMovementOrIdle(0, 0);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
