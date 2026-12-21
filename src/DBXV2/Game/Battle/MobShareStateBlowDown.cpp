#include "Game/Battle/MobShareStateBlowDown.h"
#include <cmath>
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

static const float kFixedFramesPerSec = 3932160.0f;  // 60.0f * 65536.0f

extern "C" {
extern void* g_guardEvent14157f0b8;                                            // 0x14157f0b8

int AdjustDamageReactionFlags(uint32_t* flags, Mob* mob, int mode);            // 0x14011fb50
int IsMobRemote(Mob* mob);                                                     // 0x1400d02d0
int IsMobLocal(Mob* mob);                                                      // 0x1400d0210
void MobApplyStaminaBreak(Mob* mob, float value, int flag);                    // 0x1400d8f50
void NotifyGuardBreakDealt(void* mgr, int attackerIdx);                        // 0x1401786f0
void NotifyGuardBreakTaken(void* mgr, int victimIdx);                          // 0x1401787b0
void MobOnDamageAirPostEnter(Mob* mob);                                        // 0x1400da800
void MobPlayAction(Mob* mob, int bacId);                                       // 0x1400c3be0
void MobSyncDamageAirState(Mob* mob);                                          // 0x140121160
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);              // 0x1400d8e90
int MobCheckCeilingContact(Mob* mob, float dist);                              // 0x140279620
int MobCheckGroundContact(Mob* mob, int arg);                                  // 0x1400c3b30
void MobRevertTransform(Mob* mob);                                             // 0x1400d0ed0
int MobStateCheckWallCollision(MobStateShareBase* state, float radius, Eva::EmVector* outNormal);  // 0x140118c40
void DirToAngles(const Eva::EmVector* dir, float* outYaw, float* outPitch, float* outRoll);        // 0x1402792a0
void MobSetPitch(Mob* mob, float pitch, int flag);                             // 0x1400e7950
}

inline int MobCharaKind40(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x40);
}
inline uint32_t& MobFlags54(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x54);
}
inline int& MobKnockbackFaceMode8C(Mob* mob) {
    return *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(mob) + 0x8c);
}
inline float MobCurStamina16C(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x16c);
}
inline float MobMaxStamina170(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x170);
}
inline float MobAnimTime4C0(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x4c0);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline Eva::EmVector& MobKnockbackVel1A90(Mob* mob) {
    return *reinterpret_cast<Eva::EmVector*>(reinterpret_cast<uint8_t*>(mob) + 0x1a90);
}
inline Eva::EmVector& MobKnockbackAccel1AA0(Mob* mob) {
    return *reinterpret_cast<Eva::EmVector*>(reinterpret_cast<uint8_t*>(mob) + 0x1aa0);
}
inline uint8_t* MobBdmEntry1D94(Mob* mob) {
    return reinterpret_cast<uint8_t*>(mob) + 0x1d94;
}
inline uint16_t MobBdmType1D94(const Mob* mob) {
    return *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1d94);
}
inline float MobBdmGravity1DDC(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1ddc);
}
inline uint32_t MobPendingDamageFlags1DF8(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x1df8);
}
inline Mob* MobLastAttacker1E20(Mob* mob) {
    return *reinterpret_cast<Mob**>(reinterpret_cast<uint8_t*>(mob) + 0x1e20);
}
inline float MobKnockbackDelay1E38(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e38);
}
inline float MobGroundBounceLock1E44(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e44);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

inline float LengthSq(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline Eva::EmVector Scale(float s, Eva::EmVector v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}
inline void AddTo(Eva::EmVector& a, const Eva::EmVector& b) { a.v = _mm_add_ps(a.v, b.v); }

}  // namespace

// 0x140122530
void MobShareStateBlowDown::OnEnter() {
    MobStateShareBase::OnEnter();

    m_facingApplied74 = 0;
    m_ceilingClamped28 = 0;
    m_ceilingVel30 = Eva::EmMathConst::vZero;
    m_ceilingDisp40 = Eva::EmMathConst::vZero;

    int bacId;
    {
        uint32_t flags = MobPendingDamageFlags1DF8(m_mob08);
        int backHit = AdjustDamageReactionFlags(&flags, m_mob08, 0);

        switch (MobBdmType1D94(m_mob08)) {
            case 0x19:
                bacId = (backHit != 0 ? 1 : 0) + 0x115;
                break;
            case 0x1a:
                bacId = (backHit != 0 ? 1 : 0) + 0x117;
                break;
            case 0x1b:
                bacId = (backHit != 0 ? 1 : 0) + 0x119;
                break;
            default:
                bacId = (backHit != 0 ? 1 : 0) + 0xa8;
                break;
        }
    }

    m_remoteGroundGrace70 = 0;
    if (IsMobRemote(m_mob08) != 0) {
        m_remoteGroundGrace70 = 0x80000;
    }

    uint8_t* bdm = MobBdmEntry1D94(m_mob08);
    if (bdm != nullptr) {
        float vx = *reinterpret_cast<const float*>(bdm + 0x3c);
        float vy = *reinterpret_cast<const float*>(bdm + 0x40);
        float vz = *reinterpret_cast<const float*>(bdm + 0x44);
        float speed = std::sqrt(vy * vy + vx * vx + vz * vz);
        if (speed < 0.05f) {
            float ticks = 1.0f / Common::GetNominalFrameRate() * 60.0f;
            uint32_t lowFlags = MobPendingDamageFlags1DF8(m_mob08);
            int lowBack = AdjustDamageReactionFlags(&lowFlags, m_mob08, 0);
            if (lowBack != 0) {
                bacId = (lowFlags & 0x200u) != 0 ? 0xc5 : 0;
                if ((lowFlags & 0x100u) != 0) {
                    bacId = 0xc6;
                } else if ((lowFlags & 0x200u) == 0) {
                    int mod = static_cast<int>(ticks * 2.0f);
                    bacId = ((static_cast<int>(MobAnimTime4C0(m_mob08)) % mod) != 0 ? 1 : 0) + 0xc5;
                }
            } else {
                bacId = (lowFlags & 0x200u) != 0 ? 0xc3 : 0;
                if ((lowFlags & 0x100u) != 0) {
                    bacId = 0xc4;
                } else if ((lowFlags & 0x200u) == 0) {
                    int mod = static_cast<int>(ticks * 2.0f);
                    bacId = ((static_cast<int>(MobAnimTime4C0(m_mob08)) % mod) != 0 ? 1 : 0) + 0xc3;
                }
            }
        }

        if ((*reinterpret_cast<const uint32_t*>(bdm + 0x64) & 0x10000000u) != 0) {
            uint32_t frontFlags = MobPendingDamageFlags1DF8(m_mob08);
            AdjustDamageReactionFlags(&frontFlags, m_mob08, 0);
            switch (MobBdmType1D94(m_mob08)) {
                case 0x19:
                    bacId = 0x115;
                    break;
                case 0x1a:
                    bacId = 0x117;
                    break;
                case 0x1b:
                    bacId = 0x119;
                    break;
                default:
                    bacId = 0xa8;
                    break;
            }
        }
    }

    if (MobPrevStateId(m_mob08) != MOB_STATE_STUN && MobBdmType1D94(m_mob08) == 0x14 &&
        MobCharaKind40(m_mob08) != 3) {
        float breakParam = -1.0f;
        float maxStam = MobMaxStamina170(m_mob08);
        if (maxStam > 0.0f && (MobCurStamina16C(m_mob08) / maxStam) * 100.0f > 25.0f) {
            breakParam = 4.0f;
        }
        MobApplyStaminaBreak(m_mob08, breakParam, 0);
        Mob* attacker = MobLastAttacker1E20(m_mob08);
        if (attacker != nullptr) {
            NotifyGuardBreakDealt(g_guardEvent14157f0b8, attacker->GetIndex());
        }
        NotifyGuardBreakTaken(g_guardEvent14157f0b8, m_mob08->GetIndex());
    }

    MobOnDamageAirPostEnter(m_mob08);
    MobPlayAction(m_mob08, bacId);
    MobFlags54(m_mob08) |= 0x1000u;
    MobSyncDamageAirState(m_mob08);

    m_launchAccel60 = MobKnockbackAccel1AA0(m_mob08);
    m_delayAccel50.v = Eva::EmVector(0.0f, MobBdmGravity1DDC(m_mob08), 0.0f, 0.0f).v;

    switch (GetMobAction()->m_actionIdB8) {
        case 0xa8:
        case 0xc3:
        case 0xc4:
        case 0x115:
        case 0x117:
        case 0x119:
            MobKnockbackFaceMode8C(m_mob08) = 1;
            break;
        default:
            MobKnockbackFaceMode8C(m_mob08) = 2;
            break;
    }
}

// 0x140122970
int MobShareStateBlowDown::OnUpdate(float dt) {
    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        int cancelState = CheckCancelTransition();
        if (cancelState != 0) {
            return cancelState;
        }

        if (m_facingApplied74 == 0 && (MobFlags54(m_mob08) & 0x2000u) == 0) {
            Eva::EmVector vel = MobKnockbackVel1A90(m_mob08);
            if (MobKnockbackFaceMode8C(m_mob08) == 1) {
                Eva::EmVector negVel(-vel.x, -vel.y, -vel.z, -vel.w);
                MobSetFaceDir(m_mob08, &negVel, 1);
            } else {
                MobSetFaceDir(m_mob08, &vel, 1);
            }
            if (vel.y > -0.9f) {
                Eva::EmVector curVel = MobKnockbackVel1A90(m_mob08);
                if (std::sqrt(LengthSq(curVel)) < 0.05f) {
                    curVel.y = 0.0f;
                    MobKnockbackVel1A90(m_mob08) = curVel;
                }
            }
            m_facingApplied74 = 1;
        }

        if (m_ceilingClamped28 != 0 && m_ceilingDisp40.y >= 0.0f) {
            // Under the ceiling: the rise is only counted, not shown.
            Eva::EmVector move = Eva::EmMathConst::vZero;
            float frames = dt * 60.0f;
            float one = 1.0f;
            Eva::EmVector accel = MobKnockbackDelay1E38(m_mob08) > 0.0f ? m_delayAccel50 : m_launchAccel60;
            move.v = _mm_add_ps(move.v, _mm_add_ps(Scale(frames, m_ceilingVel30).v,
                                                   Scale(frames, Scale(frames, Scale(0.5f, accel))).v));
            AddTo(m_ceilingVel30, Scale(frames, accel));
            move.w = one;
            AddTo(m_ceilingDisp40, move);
        } else if (MobKnockbackDelay1E38(m_mob08) > 0.0f) {
            MobKnockbackAccel1AA0(m_mob08) = m_delayAccel50;
        } else {
            MobKnockbackAccel1AA0(m_mob08) = m_launchAccel60;
        }

        if (m_ceilingClamped28 == 0 && MobCheckCeilingContact(m_mob08, 2.0f) != 0) {
            m_ceilingVel30 = MobKnockbackVel1A90(m_mob08);
            Eva::EmVector vel = MobKnockbackVel1A90(m_mob08);
            Eva::EmVector acc = MobKnockbackAccel1AA0(m_mob08);
            vel.y = 0.0f;
            MobKnockbackVel1A90(m_mob08) = vel;
            acc.y = 0.0f;
            MobKnockbackAccel1AA0(m_mob08) = acc;
            m_ceilingClamped28 = 1;
        }

        bool checkGround = true;
        if (IsMobRemote(m_mob08) != 0 && m_remoteGroundGrace70 > 0) {
            m_remoteGroundGrace70 -= static_cast<int>(static_cast<int64_t>(dt * kFixedFramesPerSec));
            checkGround = false;
        }

        if (checkGround && MobCheckGroundContact(m_mob08, 0) != 0 &&
            MobGroundBounceLock1E44(m_mob08) <= 0.0f) {
            MobRevertTransform(m_mob08);
            if (IsMobLocal(m_mob08) != 0 && CanEnterAction() != 0) {
                return MOB_STATE_DOWN_RECOVERY;
            }
            return ((MobPendingDamageFlags1DF8(m_mob08) & 0x800000u) != 0) ? MOB_STATE_DOWN
                                                                           : MOB_STATE_BOUND;
        }

        if (IsMobLocal(m_mob08) != 0 && CanEnterAction() != 0) {
            return MOB_STATE_DOWN_RECOVERY;
        }

        Eva::EmVector wallNormal;
        if (MobStateCheckWallCollision(this, 0.5f, &wallNormal) != 0) {
            MobSetFaceDir(m_mob08, &wallNormal, 1);
            return MOB_STATE_WALL_DOWN;
        }
    }

    Mob* mob2 = m_mob08;
    if (IsMobRemote(mob2) == 0 || MobVal273C(mob2) != 1) {
        Eva::EmVector vel = MobKnockbackVel1A90(m_mob08);
        float pitch;
        DirToAngles(&vel, nullptr, &pitch, nullptr);
        int curBac = GetMobAction()->m_actionIdB8;
        if (curBac == 0xa9 || curBac == 0x116 || curBac == 0x118) {
            pitch = -pitch;
        } else if (curBac == 0x119 || curBac == 0x11a) {
            pitch = 0.0f;
        }
        MobSetPitch(m_mob08, pitch, 0);
    }

    return 0;
}

// 0x140122d70
void MobShareStateBlowDown::ResetBlowDownState() {
    m_ceilingClamped28 = 0;
    m_launchAccel60 = Eva::EmMathConst::vZero;
    m_remoteGroundGrace70 = 0;
    m_facingApplied74 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
