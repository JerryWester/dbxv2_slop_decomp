#include "Game/Battle/MobShareStateSquashDown.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
int MobCheckGroundContact(Mob* mob, int arg);  // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);       // 0x1400c3be0
int IsMobRemote(Mob* mob);                     // 0x1400d02d0
void MobSetGrounded(Mob* mob);                 // 0x1400d0ed0
void MobSyncDamageAirState(Mob* mob);          // 0x140121160
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x140135ab0
void MobShareStateSquashDown::OnEnter() {
    MobStateShareBase::OnEnter();
    MobField<int>(m_mob08, 0x8c) = 1;
    if (!IsRemoteControlled(m_mob08)) {
        MobSetGrounded(m_mob08);
        MobPlayAction(m_mob08, 0xb4);
    }
    MobField<uint32_t>(m_mob08, 0x54) |= 0x1000;
    MobSyncDamageAirState(m_mob08);
}

// 0x140135b20
int MobShareStateSquashDown::OnUpdate(float dt) {
    (void)dt;
    if (!IsRemoteControlled(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        if (GetMobAction()->IsCurrentAnimFinished()) {
            return MOB_STATE_DOWN;
        }
        if (MobCheckGroundContact(m_mob08, 0)) {
            MobField<uint32_t>(m_mob08, 0x54) &= ~0x1000u;
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
