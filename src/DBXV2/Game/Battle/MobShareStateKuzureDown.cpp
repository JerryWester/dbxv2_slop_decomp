#include "Game/Battle/MobShareStateKuzureDown.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
int IsMobRemote(Mob* mob);  // 0x1400d02d0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x140130100
void MobShareStateKuzureDown::OnEnter() {
    MobStateShareBase::OnEnter();
}

// 0x140130110
int MobShareStateKuzureDown::OnUpdate(float dt) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        // Lands in the knockdown state, lying face down (GUESS).
        MobField<int>(m_mob08, 0x8c) = 2;
        return MOB_STATE_DOWN;
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
