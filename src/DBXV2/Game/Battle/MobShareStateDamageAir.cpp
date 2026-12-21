#include "Game/Battle/MobShareStateDamageAir.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

static const int kFallbackDamageAirBacIds[5] = {0xa1, 0xa2, 0xa3, 0xa4, 0xa5};

struct DamageAirMotionObj {
    uint8_t m_pad00[0x44];
    float m_speed44;  // +0x44
    uint8_t m_pad48[0x30];
    float m_blend78;  // +0x78
};

struct DamageAirBody4D8 {
    DamageAirMotionObj* GetMotionObj(int idx) {
        typedef DamageAirMotionObj* (__fastcall *Fn)(DamageAirBody4D8*, int);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x340 / 8])(this, idx);
    }
};

extern "C" {
int IsMobRemote(Mob* mob);                                            // 0x1400d02d0
int AdjustDamageReactionFlags(uint32_t* flags, Mob* mob, int mode);   // 0x14011fb50
void MobPlayAction(Mob* mob, int bacId);                              // 0x1400c3be0
void MotionObjResetBlend(DamageAirMotionObj* obj, float value);       // 0x14028b8f0
void MobSetHitstopFlash(Mob* mob, float frames);                      // 0x1400d5390
void MobOnDamageAirPostEnter(Mob* mob);                               // 0x1400da800
void MobSyncDamageAirState(Mob* mob);                                 // 0x140121160
int MobCheckGroundContact(Mob* mob, int arg);                         // 0x1400c3b30
void MobRevertTransform(Mob* mob);                                    // 0x1400d0ed0
}

inline uint32_t& MobFlags54(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x54);
}
inline uint32_t& MobFlags5C(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x5c);
}
inline Eva::EmRandom* MobRandomPtr(Mob* mob) {
    return reinterpret_cast<Eva::EmRandom*>(reinterpret_cast<uint8_t*>(mob) + 0x90);
}
inline DamageAirBody4D8* MobBody4D8(Mob* mob) {
    return *reinterpret_cast<DamageAirBody4D8**>(reinterpret_cast<uint8_t*>(mob) + 0x4d8);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline Eva::EmVector& MobKnockbackVel1AA0(Mob* mob) {
    return *reinterpret_cast<Eva::EmVector*>(reinterpret_cast<uint8_t*>(mob) + 0x1aa0);
}
inline uint32_t MobPendingDamageFlags1DF8(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1df8);
}
inline float MobKnockbackDelay1E38(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e38);
}
inline float MobRecoveryLock1E3C(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e3c);
}
inline float MobGroundBounceLock1E44(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e44);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

}  // namespace

// 0x140128b20
void MobShareStateDamageAir::OnEnter() {
    MobStateShareBase::OnEnter();

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        int candidates[8];
        int count = 0;
        uint32_t flags = MobPendingDamageFlags1DF8(m_mob08);
        int allowLight = AdjustDamageReactionFlags(&flags, m_mob08, 0);

        if (MobPrevStateId(m_mob08) == MOB_STATE_SPIN_DOWN) {
            if ((flags & 0x80u) != 0 || allowLight != 0) {
                candidates[0] = 0xa4;
                candidates[1] = 0xa5;
                count = 2;
            } else {
                if ((flags & 0x100u) != 0) {
                    candidates[count++] = 0xa4;
                }
                if ((flags & 0x200u) != 0) {
                    candidates[count++] = 0xa5;
                }
            }
        } else {
            if ((flags & 0x80u) != 0 || allowLight != 0) {
                candidates[count++] = 0xa1;
            }
            if ((flags & 0x100u) != 0) {
                candidates[count++] = 0xa2;
            }
            if ((flags & 0x200u) != 0) {
                candidates[count++] = 0xa3;
            }
        }

        int bacId;
        if (count != 0) {
            bacId = candidates[MobRandomPtr(m_mob08)->GetInt() % static_cast<unsigned int>(count)];
        } else {
            bacId = kFallbackDamageAirBacIds[MobRandomPtr(m_mob08)->GetInt() %
                                             (sizeof(kFallbackDamageAirBacIds) /
                                              sizeof(kFallbackDamageAirBacIds[0]))];
        }
        MobPlayAction(m_mob08, bacId);

        if (static_cast<unsigned int>(MobPrevStateId(m_mob08) - MOB_STATE_TIME_STOP_DAMAGE) <= 1u) {
            DamageAirBody4D8* body = MobBody4D8(m_mob08);
            if (body != nullptr) {
                DamageAirMotionObj* motion = body->GetMotionObj(-1);
                if (motion != nullptr) {
                    if (motion->m_blend78 < 1.0f) {
                        MotionObjResetBlend(motion, 1.0f);
                    }
                    motion->m_speed44 = 1.0f;
                    MobSetHitstopFlash(m_mob08, 0.0f);
                }
            }
        }

        MobOnDamageAirPostEnter(m_mob08);
    }

    MobFlags54(m_mob08) |= 0x1000u;
    MobSyncDamageAirState(m_mob08);

    m_velApplied2c = 0;
    if (MobKnockbackDelay1E38(m_mob08) > 0.0f) {
        m_velTimerMode28 = 1;
    } else if (MobRecoveryLock1E3C(m_mob08) > 0.0f) {
        m_velTimerMode28 = 0;
    }
    m_savedVel30 = MobKnockbackVel1AA0(m_mob08);
}

// 0x140128d50
int MobShareStateDamageAir::OnUpdate(float /*dt*/) {
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return 0;
    }

    if (m_velApplied2c == 0) {
        if ((m_velTimerMode28 == 1 && MobKnockbackDelay1E38(m_mob08) <= 0.0f) ||
            MobRecoveryLock1E3C(m_mob08) <= 0.0f) {
            m_velApplied2c = 1;
            const Eva::EmVector& vel = m_savedVel30;
            MobKnockbackVel1AA0(m_mob08) = vel;
            MobFlags5C(m_mob08) &= ~0x200000u;
        }
    }

    int cancelState = CheckCancelTransition();
    if (cancelState != 0) {
        return cancelState;
    }

    if (MobCheckGroundContact(m_mob08, 0) != 0 && MobGroundBounceLock1E44(m_mob08) <= 0.0f) {
        MobRevertTransform(m_mob08);
        if (CanEnterAction() != 0) {
            return MOB_STATE_DOWN_RECOVERY;
        }
        return ((MobPendingDamageFlags1DF8(m_mob08) & 0x800000u) != 0) ? MOB_STATE_DOWN : MOB_STATE_BOUND;
    }

    if (CanEnterAction() != 0) {
        return MOB_STATE_DOWN_RECOVERY;
    }

    return 0;
}

// 0x140128e60
void MobShareStateDamageAir::ResetAirDamageState() {
    m_velTimerMode28 = 1;
    m_velApplied2c = 0;
    m_savedVel30 = Eva::EmMathConst::vZero;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
