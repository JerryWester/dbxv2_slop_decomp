#include "Game/Battle/MobShareStateDown.h"
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct DownActionMapper {
    int CanWakeup(Mob* mob) {
        typedef int (__fastcall *Fn)(DownActionMapper*, Mob*);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x48 / 8])(this, mob);
    }
};

static const int kDownBacTable[12] = {
    0x51,  0x52,  0xc8,  0xc9,  0x2ee, 0x2ef,
    0xdc,  0xdd,  0xde,  0xdf,  0x2f0, 0x2f1,
};

extern "C" {
int IsMobRemote(Mob* mob);                         // 0x1400d02d0
uint64_t MobGetStatusFlags(Mob* mob);              // 0x1400c8b00
void MobPlayAction(Mob* mob, int bacId);           // 0x1400c3be0
DownActionMapper* MobGetActionMapper(Mob* mob);    // 0x1400c8a70
void MobSetGrounded(Mob* mob);                     // 0x1400d0ed0
}

inline uint32_t MobFlags54(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline int MobPosture8C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x8c);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline uint32_t MobDamageFlags1DF8(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1df8);
}
inline float MobDownLockTimer1E40(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e40);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

inline int MobVCallIsBossGuardBroken(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*);
    void** vtbl = *reinterpret_cast<void***>(mob);
    return reinterpret_cast<Fn>(vtbl[0x1f0 / 8])(mob);
}

}  // namespace

// 0x1401295b0
void MobShareStateDown::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        int bacId = -1;
        int idx = (MobPosture8C(m_mob08) == 2) ? 1 : 0;
        if ((MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
            idx += 2;
        } else if ((MobDamageFlags1DF8(m_mob08) & 0x800000u) != 0) {
            idx += 4;
        }
        if (MobVCallIsBossGuardBroken(m_mob08) != 0) {
            idx += 6;
        }
        if (static_cast<unsigned int>(idx) < 12u) {
            bacId = kDownBacTable[idx];
        }
        if (MobPrevStateId(m_mob08) != MOB_STATE_CMN_REACTION) {
            MobPlayAction(m_mob08, bacId);
        }
    }
    *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(this) + 0x14) = 1.0f / 6.0f;
}

// 0x140129670
int MobShareStateDown::OnUpdate(float dt) {
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return 0;
    }

    int cancel = CheckCancelTransition();
    if (cancel != 0) {
        return cancel;
    }

    float& timer = *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(this) + 0x14);
    if (IsMobRemote(m_mob08) == 0 && MobDownLockTimer1E40(m_mob08) <= 0.0f) {
        if (CanEnterAction() != 0) {
            return MOB_STATE_DOWN_RECOVERY;
        }
        if (timer <= 0.0f) {
            if (MobVCallIsBossGuardBroken(m_mob08) == 0) {
                return MOB_STATE_WAKEUP;
            }
            DownActionMapper* mapper = MobGetActionMapper(m_mob08);
            if (mapper->CanWakeup(m_mob08) != 0) {
                return MOB_STATE_WAKEUP;
            }
            if ((MobFlags54(m_mob08) & 0x30u) != 0) {
                MobSetGrounded(m_mob08);
            }
        }
    }

    timer -= dt;
    if (timer < 0.0f) {
        timer = 0.0f;
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
