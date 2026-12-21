#include "Game/Battle/MobShareStateTaiyou.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAC_BLINDED = 0xb0;  // GUESS: name; 0xb1 in the air

extern "C" {
void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
int IsMobRemote(Mob* mob);                // 0x1400d02d0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x140137ae0
void MobShareStateTaiyou::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    MobPlayAction(m_mob08, BAC_BLINDED + ((MobField<unsigned int>(m_mob08, 0x54) & 0x30) != 0 ? 1 : 0));
}

// 0x14012b160, shared with GuardBreak, YorokeDamage and ExSkillDm2Warp.
int MobShareStateTaiyou::OnUpdate(float dt) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
