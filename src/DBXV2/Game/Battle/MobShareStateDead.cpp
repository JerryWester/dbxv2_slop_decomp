#include "Game/Battle/MobShareStateDead.h"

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

// 0x140128fe0
void MobShareStateDead::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    m_mob08->vf61();  // GUESS: starts the knockout
}

// 0x140129030 (also MobShareStateRebirth::OnUpdate)
int MobShareStateDead::OnUpdate(float) {
    IsMobRemote(m_mob08);
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
