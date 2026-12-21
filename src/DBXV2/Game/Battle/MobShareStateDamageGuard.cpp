#include "Game/Battle/MobShareStateDamageGuard.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct DamageGuardActionMapper {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual int ResolveBacId(Mob* mob, int bacId);  // slot 6 (+0x30)
};

extern "C" {
int IsMobRemote(Mob* mob);                                              // 0x1400d02d0
int IsMobLocal(Mob* mob);                                               // 0x1400d0210
int MobCheckTransformReset(Mob* mob, float value);                      // 0x1400d00c0
void MobRevertTransform(Mob* mob);                                      // 0x1400d0ed0
void AdjustDamageReactionFlags(uint32_t* flags, Mob* mob, int mode);    // 0x14011fb50
DamageGuardActionMapper* MobGetActionMapper(Mob* mob);                  // 0x1400c8a70
void MobPlayAction(Mob* mob, int bacId);                                // 0x1400c3be0
}

inline uint32_t MobFlags54(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline uint32_t MobPendingDamageFlags1DF8(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1df8);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}
}  // namespace

// 0x140128e80
void MobShareStateDamageGuard::OnEnter() {
    MobStateShareBase::OnEnter();

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return;
    }

    if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
        MobRevertTransform(m_mob08);
    }

    uint32_t flags = MobPendingDamageFlags1DF8(m_mob08);
    AdjustDamageReactionFlags(&flags, m_mob08, 0);

    int bacId = 0x3c;
    if ((flags & 0x100u) != 0) {
        bacId = 0x3e;
    } else if ((flags & 0x200u) != 0) {
        bacId = 0x40;
    }

    // The airborne variant is the next id.
    bacId += (MobFlags54(m_mob08) & 0x30u) != 0 ? 1 : 0;
    const int& action = bacId;
    int resolvedId = MobGetActionMapper(m_mob08)->ResolveBacId(m_mob08, action);
    MobPlayAction(m_mob08, resolvedId);
}

// 0x140128f50
int MobShareStateDamageGuard::OnUpdate(float /*dt*/) {
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return 0;
    }

    int cancelState = CheckCancelTransition();
    if (cancelState != 0) {
        return cancelState;
    }

    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        if (IsMobLocal(m_mob08) != 0) {
            return CheckMovementOrIdle(0, 0);
        }
        return MOB_STATE_GUARD;
    }

    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
