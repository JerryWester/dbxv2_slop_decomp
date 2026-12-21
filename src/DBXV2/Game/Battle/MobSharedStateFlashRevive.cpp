#include "Game/Battle/MobSharedStateFlashRevive.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

extern "C" {
int IsMobRemote(Mob* mob);                // 0x1400d02d0
void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
}

// 0x14012b980
void MobSharedStateFlashRevive::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsMobRemote(m_mob08) == 0) {
        MobPlayAction(m_mob08, 0x2da);
    }
}

// 0x14012b9c0
int MobSharedStateFlashRevive::OnUpdate(float) {
    int next = 0;
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        next = CheckMovementOrIdle(0, 0);
    }
    return next;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
