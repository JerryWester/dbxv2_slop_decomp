#include "Game/Battle/MobShareStateWakeup.h"
#include <xmmintrin.h>
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct WakeupActionMapper {
    int GetBossWakeupState(Mob* mob) {
        typedef int (__fastcall *Fn)(WakeupActionMapper*, Mob*);
        void** vtbl = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtbl[0x48 / 8])(this, mob);
    }
};

// 0x340-byte Mob status/gauge snapshot at Mob+0xb0..+0x3ef.
struct MobStatusBlock340 {
    uint8_t m_pad00[0x50];
    float m_curHp50;          // Mob+0x100
    float m_maxHp54;          // Mob+0x104
    uint64_t m_unk58;         // Mob+0x108
    uint8_t m_pad60[0x4c];
    uint32_t m_unkAC;         // Mob+0x15c
    uint8_t m_padB0[0x0c];
    float m_curStaminaBC;     // Mob+0x16c
    float m_maxStaminaC0;     // Mob+0x170
    uint8_t m_padC4[0x14];
    float m_unkD8;            // Mob+0x188
    uint8_t m_padDC[0x0c];
    float m_reviveHpPctE8;    // Mob+0x198
    uint8_t m_padEC[0x254];
};

extern "C" {
extern void* g_guardEvent14157f0b8;                                 // 0x14157f0b8
extern void* g_battleMgr1415681c0;                                  // 0x1415681c0

void NotifyBossWakeup(void* mgr, int mobIdx);                       // 0x1401793e0
Mob* GetBattleMobBySlot(int slot);                                  // 0x1402799e0
int BattleMgrAreHostile(void* mgr, int idxA, int idxB);             // 0x140156480
void NotifyPlayerBossWakeup(void* mgr, int mobIdx);                 // 0x1401794a0
int IsMobRemote(Mob* mob);                                          // 0x1400d02d0
uint64_t MobGetStatusFlags(Mob* mob);                               // 0x1400c8b00
void MobPlayAction(Mob* mob, int bacId);                            // 0x1400c3be0
WakeupActionMapper* MobGetActionMapper(Mob* mob);                   // 0x1400c8a70
int MobUseCustomBossReviveHp(Mob* mob);                             // 0x1400d02c0
void MobStatusBlockNormalize(MobStatusBlock340* status);            // 0x1401184e0
}

inline int MobIndex44(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x44);
}
inline uint32_t& MobFlags68(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x68);
}
inline uint32_t MobFlags6C(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x6c);
}
inline int MobPosture8C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x8c);
}
inline MobStatusBlock340& MobStatusB0(Mob* mob) {
    return *reinterpret_cast<MobStatusBlock340*>(reinterpret_cast<uint8_t*>(mob) + 0xb0);
}
inline float MobAlertRangeSq1A4(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1a4);
}
inline uint16_t MobLastBdmType1D94(const Mob* mob) {
    return *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1d94);
}
inline Mob* MobLockTarget(Mob* mob) {
    return *reinterpret_cast<Mob**>(reinterpret_cast<uint8_t*>(mob) + 0x2020);
}
inline int MobLockMode(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x2134);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

inline int MobVCallIsBossGuardBroken(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*);
    void** vtbl = *reinterpret_cast<void***>(mob);
    return reinterpret_cast<Fn>(vtbl[0x1f0 / 8])(mob);
}

inline void MobVCallOnBossRevive(Mob* mob) {
    typedef void (__fastcall *Fn)(Mob*);
    void** vtbl = *reinterpret_cast<void***>(mob);
    reinterpret_cast<Fn>(vtbl[0x1e0 / 8])(mob);
}

}  // namespace

// 0x140139c40
void MobShareStateWakeup::OnEnter() {
    MobStateShareBase::OnEnter();

    if (MobVCallIsBossGuardBroken(m_mob08) != 0) {
        NotifyBossWakeup(g_guardEvent14157f0b8, MobIndex44(m_mob08));
        for (int i = 0; i < 14; ++i) {
            void* battleMgr = g_battleMgr1415681c0;
            Mob* other = GetBattleMobBySlot(i);
            if (m_mob08 != other && other != nullptr &&
                BattleMgrAreHostile(battleMgr, MobIndex44(m_mob08), MobIndex44(other)) != 0) {
                Mob* self = m_mob08;
                __m128 selfPos = _mm_loadu_ps(
                    reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(self) + 0x1a70));
                __m128 otherPos = _mm_loadu_ps(
                    reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(other) + 0x1a70));
                __m128 diff = _mm_sub_ps(selfPos, otherPos);
                float dx = _mm_cvtss_f32(diff);
                float dy = _mm_cvtss_f32(_mm_shuffle_ps(diff, diff, 0x55));
                float dz = _mm_cvtss_f32(_mm_shuffle_ps(diff, diff, 0xaa));
                float distSq = dy * dy + dx * dx + dz * dz;
                if (distSq <= MobAlertRangeSq1A4(other)) {
                    int lockMode = MobLockMode(other);
                    Mob* locked = nullptr;
                    if (lockMode < 2 && lockMode >= 0) {
                        locked = MobLockTarget(other);
                    }
                    if (locked == self) {
                        NotifyPlayerBossWakeup(g_guardEvent14157f0b8, MobIndex44(other));
                    }
                }
            }
        }
    }

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return;
    }

    int posture = MobPosture8C(m_mob08);
    uint64_t hover = MobGetStatusFlags(m_mob08) & 0x10u;
    int bacId;
    if (posture == 1) {
        bacId = (hover != 0) ? 0xca : 0x53;
    } else {
        bacId = (hover != 0) ? 0xcb : 0x54;
    }
    MobPlayAction(m_mob08, bacId);
}

// 0x140139dc0
int MobShareStateWakeup::OnUpdate(float dt) {
    (void)dt;
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        int cancel = CheckCancelTransition();
        if (cancel != 0) {
            return cancel;
        }

        if (GetMobAction()->IsCurrentAnimFinished() != 0) {
            if (MobVCallIsBossGuardBroken(m_mob08) != 0) {
                WakeupActionMapper* mapper = MobGetActionMapper(m_mob08);
                int nextState = mapper->GetBossWakeupState(m_mob08);
                if (nextState != 0) {
                    MobVCallOnBossRevive(m_mob08);
                    Mob* self = m_mob08;
                    MobStatusBlock340 status = MobStatusB0(self);
                    status.m_unk58 = 0;
                    status.m_curStaminaBC = status.m_maxStaminaC0;
                    status.m_unkAC = 0;
                    status.m_unkD8 = -1.0f;

                    float maxHp = status.m_maxHp54;
                    float heal = maxHp;
                    if (status.m_reviveHpPctE8 > 0.0f) {
                        heal = status.m_reviveHpPctE8 * 0.01f * maxHp;
                    }
                    int useCustom = MobUseCustomBossReviveHp(self);
                    float cur = status.m_maxHp54;
                    if (useCustom != 0) {
                        if (heal < cur) {
                            cur = heal;
                        }
                    } else {
                        cur *= 0.2f;
                    }
                    status.m_curHp50 = cur;
                    MobStatusBlockNormalize(&status);
                    MobStatusB0(m_mob08) = status;
                    return nextState;
                }
            }

            if (MobLastBdmType1D94(m_mob08) == 0x14) {
                return MOB_STATE_STUN;
            }
            if ((MobFlags6C(m_mob08) & 2u) == 0) {
                MobFlags68(m_mob08) &= ~2u;
                return CheckMovementOrIdle(0, 0);
            }
            if ((MobFlags68(m_mob08) & 2u) != 0) {
                return MOB_STATE_STUN;
            }
            return CheckMovementOrIdle(0, 0);
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
