#include "Game/Battle/MobShareStateSpinDown.h"

#include <cmath>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
int MobCheckGroundContact(Mob* mob, int arg);                      // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                           // 0x1400c3be0
int IsMobRemote(Mob* mob);                                         // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                     // 0x1400d0ed0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                     // 0x1400da800
void MobSyncDamageAirState(Mob* mob);                              // 0x140121160
int MobCheckCeilingContact(Mob* mob, float dist);                  // 0x140279620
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
inline void Normalize(Eva::EmVector& v) {
    float length = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
}

inline Eva::EmVector Scale(Eva::EmVector v, float s) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}
inline Eva::EmVector Scale(float s, Eva::EmVector v) { return Scale(v, s); }
inline Eva::EmVector Add(Eva::EmVector a, Eva::EmVector b) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

}  // namespace

// 0x1401356f0
void MobShareStateSpinDown::OnEnter() {
    MobStateShareBase::OnEnter();
    m_ceilingClamped28 = 0;
    m_ceilingVel30 = Eva::EmMathConst::vZero;
    m_ceilingDisp40 = Eva::EmMathConst::vZero;
    m_remoteGroundGrace70 = 0;
    if (IsMobRemote(m_mob08)) {
        m_remoteGroundGrace70 = 0x80000;
    }
    MobField<int>(m_mob08, 0x8c) = 1;
    // Faces against the launch direction.
    Eva::EmVector dir = MobField<Eva::EmVector>(m_mob08, 0x1d70);
    Normalize(dir);
    dir = Eva::EmVector(-dir.x, -dir.y, -dir.z, -dir.w);
    MobSetFaceDir(m_mob08, &dir, 1);
    if (!IsRemoteControlled(m_mob08)) {
        MobSetAirborne(m_mob08);
        MobPlayAction(m_mob08, 0xaa);
    }
    MobField<uint32_t>(m_mob08, 0x54) |= 0x1000;
    MobSyncDamageAirState(m_mob08);
    m_launchAccel60 = MobAccel(m_mob08);
    m_delayAccel50.v = Eva::EmVector(0.0f, MobField<float>(m_mob08, 0x1ddc), 0.0f, 0.0f).v;
}

// 0x140135890
int MobShareStateSpinDown::OnUpdate(float dt) {
    if (!IsRemoteControlled(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        if (m_ceilingClamped28 != 0 && m_ceilingDisp40.y >= 0.0f) {
            // Under the ceiling: the rise is only counted, not shown.
            Eva::EmVector move = Eva::EmMathConst::vZero;
            __m128 step = _mm_set1_ps(dt * 60.0f);
            const Eva::EmVector& accel =
                MobField<float>(m_mob08, 0x1e38) > 0.0f ? m_delayAccel50 : m_launchAccel60;
            move.v = _mm_add_ps(move.v, _mm_add_ps(_mm_mul_ps(step, m_ceilingVel30.v), _mm_mul_ps(step, _mm_mul_ps(step, _mm_mul_ps(_mm_set1_ps(0.5f), accel.v)))));
            Eva::EmVector velocity = m_ceilingVel30;
            velocity.v = _mm_add_ps(velocity.v, _mm_mul_ps(step, accel.v));
            m_ceilingVel30 = velocity;
            move.w = 1.0f;
            Eva::EmVector total = m_ceilingDisp40;
            total.v = _mm_add_ps(total.v, move.v);
            m_ceilingDisp40 = total;
        } else {
            if (MobField<float>(m_mob08, 0x1e38) > 0.0f) {
                MobAccel(m_mob08) = m_delayAccel50;
            } else {
                MobAccel(m_mob08) = m_launchAccel60;
            }
        }
        if (m_ceilingClamped28 == 0 && MobCheckCeilingContact(m_mob08, 2.0f)) {
            m_ceilingVel30 = MobVelocity(m_mob08);
            Eva::EmVector velocity = MobVelocity(m_mob08);
            Eva::EmVector accel = MobAccel(m_mob08);
            velocity.y = 0.0f;
            MobVelocity(m_mob08) = velocity;
            accel.y = 0.0f;
            MobAccel(m_mob08) = accel;
            m_ceilingClamped28 = 1;
        }
        if (IsMobRemote(m_mob08) && m_remoteGroundGrace70 > 0) {
            m_remoteGroundGrace70 -= static_cast<int>(static_cast<int64_t>(dt * 3932160.0f));
        } else if (MobCheckGroundContact(m_mob08, 0) && MobField<float>(m_mob08, 0x1e44) <= 0.0f) {
            MobSetGrounded(m_mob08);
            if (CanEnterAction()) {
                return MOB_STATE_DOWN_RECOVERY;
            }
            return (MobField<uint32_t>(m_mob08, 0x1df8) & 0x800000) != 0 ? MOB_STATE_DOWN : MOB_STATE_BOUND;
        }
        if (CanEnterAction()) {
            return MOB_STATE_DOWN_RECOVERY;
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
