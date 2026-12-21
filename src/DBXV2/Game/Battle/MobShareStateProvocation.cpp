#include "Game/Battle/MobShareStateProvocation.h"

#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
int IsMobRemote(Mob* mob);  // 0x1400d02d0
}

inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(mob) + 0x273c) == 1;
}

}  // namespace

// Folds with MobShareStateKuzureDown::OnEnter (0x140130100).
void MobShareStateProvocation::OnEnter() {
    MobStateShareBase::OnEnter();
}

// 0x140131610
int MobShareStateProvocation::OnUpdate(float) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    return CheckMovementOrIdle(0, 0);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
