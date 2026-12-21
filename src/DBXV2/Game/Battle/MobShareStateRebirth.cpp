#include "Game/Battle/MobShareStateRebirth.h"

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

// 0x140131660
void MobShareStateRebirth::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    m_mob08->vf60();  // GUESS: starts the revive
}

// Folds with MobShareStateDead::OnUpdate (0x140129030).
int MobShareStateRebirth::OnUpdate(float) {
    IsMobRemote(m_mob08);
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
