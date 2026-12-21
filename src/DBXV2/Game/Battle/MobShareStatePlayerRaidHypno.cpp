#include "Game/Battle/MobShareStatePlayerRaidHypno.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}

}  // namespace

// 0x1401313d0
void MobShareStatePlayerRaidHypno::OnEnter() {
    MobStateShareBase::OnEnter();
    MobField<unsigned int>(m_mob08, 0x78) |= 0x20;
    if (GetMobAction()->m_actionIdB8 != 0x307) {
        MobPlayAction(m_mob08, 0x307);
    }
}

// Folds with MobShareStateHypnoPrev::OnExit (0x14012edb0).
void MobShareStatePlayerRaidHypno::OnExit() {
    MobField<unsigned int>(m_mob08, 0x78) &= ~0x20u;
}

// 0x140131420
int MobShareStatePlayerRaidHypno::OnUpdate(float) {
    int next = m_mob08->vf62() != 0 ? CheckMovementOrIdle(0, 0) : CheckCancelTransition();
    if (next == 0) {
        if (GetMobAction()->IsCurrentAnimFinished() != 0) {
            next = MOB_STATE_PLAYER_RAID_HYPNO_RECOVERY;
        }
    }
    return next;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
