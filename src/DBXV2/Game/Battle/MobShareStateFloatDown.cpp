#include "Game/Battle/MobShareStateFloatDown.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Actions by [hit from behind][launch delay over][height].
const int kFloatBacIds[12] = {
    0x109, 0x10d, 0x111, 0x10a, 0x10e, 0x112,
    0x10b, 0x10f, 0x113, 0x10c, 0x110, 0x114,
};

struct FloatMotion {
    uint8_t m_pad00[0x44];
    float m_speed44;  // +0x44
    uint8_t m_pad48[0x30];
    float m_blend78;  // +0x78
};
struct FloatBody {
    FloatMotion* GetMotion(int index) {
        typedef FloatMotion*(__fastcall * Fn)(FloatBody*, int);
        void** vtable = *reinterpret_cast<void***>(this);
        return reinterpret_cast<Fn>(vtable[0x340 / 8])(this, index);
    }
};

extern "C" {
extern void* g_guardEvent14157f0b8;  // 0x14157f0b8

int MobCheckGroundContact(Mob* mob, int arg);                        // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                             // 0x1400c3be0
void MobSetGrounded(Mob* mob);                                       // 0x1400d0ed0
int IsMobRemote(Mob* mob);                                           // 0x1400d02d0
void MobSetHitstopFlash(Mob* mob, float frames);                     // 0x1400d5390
void MobApplyStaminaBreak(Mob* mob, float value, int flag);          // 0x1400d8f50
void MobSetAirborne(Mob* mob);                                       // 0x1400da800
int AdjustDamageReactionFlags(uint32_t* flags, Mob* mob, int mode);  // 0x14011fb50
void MobSyncDamageAirState(Mob* mob);                                // 0x140121160
void NotifyGuardBreakDealt(void* mgr, int attackerIdx);              // 0x1401786f0
void NotifyGuardBreakTaken(void* mgr, int victimIdx);                // 0x1401787b0
int MobCheckCeilingContact(Mob* mob, float dist);                    // 0x140279620
void MotionObjResetBlend(FloatMotion* motion, float value);          // 0x14028b8f0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline Eva::EmVector& MobVelocity(Mob* mob) { return MobField<Eva::EmVector>(mob, 0x1a90); }
inline Eva::EmVector& MobAccel(Mob* mob) { return MobField<Eva::EmVector>(mob, 0x1aa0); }
inline Eva::EmVector Scale(float s, Eva::EmVector v) {
    Eva::EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_set1_ps(s), v.v));
    return r;
}

}  // namespace

// 0x14012ba20
void MobShareStateFloatDown::OnEnter() {
    MobStateShareBase::OnEnter();
    m_isDelayed70 = 1;
    m_ceilingClamped78 = 0;
    m_ceilingVel30 = Eva::EmMathConst::vZero;
    m_ceilingDisp40 = Eva::EmMathConst::vZero;
    uint32_t flags = MobField<uint32_t>(m_mob08, 0x1df8);
    m_isBackHit74 = AdjustDamageReactionFlags(&flags, m_mob08, 0);
    m_damageType7c = MobField<uint16_t>(m_mob08, 0x1d94);

    if (MobField<int>(m_mob08, 0x15c4) != MOB_STATE_STUN && m_damageType7c == 0x15 &&
        MobField<int>(m_mob08, 0x40) != 3) {
        float value = -1.0f;
        float maxStamina = MobField<float>(m_mob08, 0x170);
        if (maxStamina > 0.0f && MobField<float>(m_mob08, 0x16c) / maxStamina * 100.0f > 25.0f) {
            value = 4.0f;
        }
        MobApplyStaminaBreak(m_mob08, value, 0);
        Mob* attacker = MobField<Mob*>(m_mob08, 0x1e20);
        if (attacker != nullptr) {
            NotifyGuardBreakDealt(g_guardEvent14157f0b8, attacker->GetIndex());
        }
        NotifyGuardBreakTaken(g_guardEvent14157f0b8, m_mob08->GetIndex());
    }

    PlayFloatAction();
    MobSetAirborne(m_mob08);
    if (m_isBackHit74 == 0 && m_damageType7c == 8) {
        MobField<int>(m_mob08, 0x8c) = 2;
    } else {
        MobField<int>(m_mob08, 0x8c) = 1;
    }
    MobSyncDamageAirState(m_mob08);
    m_launchAccel60 = MobAccel(m_mob08);
    m_delayAccel50.v = Eva::EmVector(0.0f, MobField<float>(m_mob08, 0x1ddc), 0.0f, 0.0f).v;
}

// 0x14012bba0
int MobShareStateFloatDown::OnUpdate(float dt) {
    if (!IsRemoteControlled(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        if (m_ceilingClamped78 != 0 && m_ceilingDisp40.y >= 0.0f) {
            // Under the ceiling: the rise is only counted, not shown.
            Eva::EmVector move = Eva::EmMathConst::vZero;
            Eva::EmVector accel = m_delayAccel50;
            if (MobField<float>(m_mob08, 0x1e38) <= 0.0f && m_damageType7c != 6 && m_damageType7c != 0x15) {
                accel = m_launchAccel60;
            }
            float frames = dt * 60.0f;
            move.v = _mm_add_ps(move.v, _mm_add_ps(Scale(frames, m_ceilingVel30).v,
                                                   Scale(frames, Scale(frames, Scale(0.5f, accel))).v));
            m_ceilingVel30.v = _mm_add_ps(m_ceilingVel30.v, Scale(frames, accel).v);
            move.w = 1.0f;
            m_ceilingDisp40.v = _mm_add_ps(m_ceilingDisp40.v, move.v);
        } else if (MobField<float>(m_mob08, 0x1e38) > 0.0f) {
            MobAccel(m_mob08) = m_delayAccel50;
        } else if (m_damageType7c != 6 && m_damageType7c != 0x15) {
            MobAccel(m_mob08) = m_launchAccel60;
        }
        if (m_ceilingClamped78 == 0 && MobCheckCeilingContact(m_mob08, 2.0f)) {
            m_ceilingVel30 = MobVelocity(m_mob08);
            Eva::EmVector velocity = MobVelocity(m_mob08);
            Eva::EmVector accel = MobAccel(m_mob08);
            velocity.y = 0.0f;
            accel.y = 0.0f;
            MobVelocity(m_mob08) = velocity;
            MobAccel(m_mob08) = accel;
            m_ceilingClamped78 = 1;
        }
        if (m_isDelayed70 != 0 && MobField<float>(m_mob08, 0x1e38) <= 0.0f) {
            m_isDelayed70 = 0;
            PlayFloatAction();
        }
        if (MobCheckGroundContact(m_mob08, 0) && MobField<float>(m_mob08, 0x1e44) <= 0.0f) {
            MobSetGrounded(m_mob08);
            if (CanEnterAction()) {
                return MOB_STATE_DOWN_RECOVERY;
            }
            return (MobField<uint32_t>(m_mob08, 0x1df8) & 0x800000) != 0 ? MOB_STATE_DOWN : MOB_STATE_BOUND;
        }
        if (CanEnterAction()) {
            return MOB_STATE_DOWN_RECOVERY;
        }
        if ((m_damageType7c == 6 || m_damageType7c == 0x15) &&
            MobField<MobAction>(m_mob08, 0x11d0).IsCurrentAnimFinished()) {
            return CheckMovementOrIdle(0, 0);
        }
    }
    return 0;
}

// 0x14012be00
void MobShareStateFloatDown::PlayFloatAction() {
    unsigned int index;
    switch (m_damageType7c) {
    case 5:
        index = 0;
        break;
    case 6:
    case 0x15:
        index = 1;
        break;
    case 8:
        index = 2;
        break;
    default:
        MobPlayAction(m_mob08, 0x10a);
        goto played;
    }
    if (m_isBackHit74 != 0) {
        index += 6;
    }
    if (m_isDelayed70 == 0) {
        index += 3;
    }
    if (index >= sizeof(kFloatBacIds) / sizeof(kFloatBacIds[0])) {
        return;
    }
    MobPlayAction(m_mob08, kFloatBacIds[index]);
played:

    // Coming out of a time stop: the motion runs again at full speed.
    if (static_cast<unsigned int>(MobField<int>(m_mob08, 0x15c4) - MOB_STATE_TIME_STOP_DAMAGE) <= 1u) {
        FloatBody* body = MobField<FloatBody*>(m_mob08, 0x4d8);
        if (body != nullptr) {
            FloatMotion* motion = body->GetMotion(-1);
            if (motion != nullptr) {
                if (motion->m_blend78 < 1.0f) {
                    MotionObjResetBlend(motion, 1.0f);
                }
                motion->m_speed44 = 1.0f;
                MobSetHitstopFlash(m_mob08, 0.0f);
            }
        }
    }
    MobField<uint32_t>(m_mob08, 0x54) |= 0x1000;
}

// 0x14012bee0
void MobShareStateFloatDown::Reset() {
    m_damageType7c = -1;
    m_isDelayed70 = 0;
    m_isBackHit74 = 0;
    m_ceilingClamped78 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
