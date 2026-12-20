#include "Game/Battle/MobShareStateYorokeDamage.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
void MobPlayAction(Mob* mob, int bacId);                             // 0x1400c3be0
int IsMobRemote(Mob* mob);                                           // 0x1400d02d0
int AdjustDamageReactionFlags(uint32_t* flags, Mob* mob, int mode);  // 0x14011fb50
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline Eva::EmRandom* MobRandom(Mob* mob) {
    return reinterpret_cast<Eva::EmRandom*>(reinterpret_cast<uint8_t*>(mob) + 0x90);
}

}  // namespace

// 0x14013a3e0
void MobShareStateYorokeDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsRemoteControlled(m_mob08)) {
        return;
    }
    MobPlayAction(m_mob08, SelectStaggerBacId());
}

// 0x14012b160, shared with GuardBreak, Taiyou and ExSkillDm2Warp.
int MobShareStateYorokeDamage::OnUpdate(float dt) {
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

// 0x14013a430
// Picks a stagger action from the hit's direction and strength flags (Mob+0x1df8);
// each id has an air version at id + 1.
int MobShareStateYorokeDamage::SelectStaggerBacId() {
    int candidates[32];
    int count = 0;
    uint32_t flags = MobField<uint32_t>(m_mob08, 0x1df8);
    int allowLight = AdjustDamageReactionFlags(&flags, m_mob08, 0);

    if ((flags & 0x01u) != 0) {
        if (allowLight != 0) candidates[count++] = 0x97;
        if ((flags & 0x80u) != 0) candidates[count++] = 0x95;
        if ((flags & 0x100u) != 0) candidates[count++] = 0x99;
        if ((flags & 0x200u) != 0) candidates[count++] = 0x9b;
    }
    if ((flags & 0x02u) != 0) {
        if (allowLight != 0) candidates[count++] = 0x8f;
        if ((flags & 0x80u) != 0) candidates[count++] = 0x8d;
        if ((flags & 0x100u) != 0) candidates[count++] = 0x91;
        if ((flags & 0x200u) != 0) candidates[count++] = 0x93;
    }
    if ((flags & 0x04u) != 0) {
        if (allowLight != 0) candidates[count++] = 0x9f;
        if ((flags & 0x80u) != 0) candidates[count++] = 0x9d;
    }

    if (static_cast<unsigned int>(count) >= 32u) {
        count = 31;
    }

    int bacId;
    if (count > 0) {
        int air = (MobField<uint32_t>(m_mob08, 0x54) & 0x30u) != 0 ? 1 : 0;
        bacId = candidates[MobRandom(m_mob08)->GetInt() % static_cast<unsigned int>(count)] + air;
    } else {
        int fallback[20] = {
            0x8d, 0x8e, 0x8f, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96,
            0x97, 0x98, 0x99, 0x9a, 0x9b, 0x9c, 0x9d, 0x9e, 0x9f, 0xa0,
        };
        int air = (MobField<uint32_t>(m_mob08, 0x54) & 0x30u) != 0 ? 1 : 0;
        bacId = fallback[MobRandom(m_mob08)->GetInt() % (sizeof(fallback) / sizeof(fallback[0]))] + air;
    }
    return bacId;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
