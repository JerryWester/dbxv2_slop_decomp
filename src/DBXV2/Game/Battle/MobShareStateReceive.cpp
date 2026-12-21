#include "Game/Battle/MobShareStateReceive.h"

#include <cmath>
#include <cstdint>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

struct OnlineSession {
    int IsOnline();  // 0x1401fda40
};
extern OnlineSession* g_14157f0b0;

namespace {

// Actions of the state. Fighters of body kind 12 use the last two instead.
enum ReceiveAction {
    BAC_BREAK_AWAY = 0x10,  // the airborne run loop
    BAC_RECEIVE_START = 0x127,
    BAC_RECEIVE_LOOP = 0x128,
    BAC_RECEIVE_END_129 = 0x129,
    BAC_RECEIVE_PUSH = 0x12a,
    BAC_RECEIVE_RELEASE = 0x12b,
    BAC_RECEIVE_GIANT = 0x320,
    BAC_RECEIVE_GIANT_ALT = 0x321,
};

extern "C" {
void MobPlayAction(Mob* mob, int bacId);                                            // 0x1400c3be0
int MobGetBodyKind(Mob* mob);                                                       // 0x1400c8bb0 (Mob+0x22ec)
int IsMobRemote(Mob* mob);                                                          // 0x1400d02d0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);                   // 0x1400d8e90
void MobSetPitch(Mob* mob, float pitch, int flag);                                  // 0x1400e7950
float AngleDelta(float from, float to);                                             // 0x140278b90
void DirToAngles(const Eva::EmVector* dir, float* yaw, float* pitch, float* roll);  // 0x1402792a0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline int IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}
inline float FixedToFloat(int fixed) {
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}
inline bool IsNotEqual(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}
inline bool IsContactOver(int online, float time) {
    if (online != 0) {
        if (time >= 1.0f / 3.0f) return true;
        return false;
    }
    if (time >= 1.0f / 6.0f) return true;
    return false;
}
inline Eva::EmVector SubVec(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector out;
    out.v = _mm_sub_ps(_mm_loadu_ps(&a.x), b.v);
    return out;
}
inline void Normalize3(Eva::EmVector& v) {
    float length = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
}

}  // namespace

// 0x1401316b0
void MobShareStateReceive::OnEnter() {
    MobStateShareBase::OnEnter();
    m_released28 = 0;
    m_freeTime2c = 0.0f;
    m_contactTime30 = 0.0f;
    if (GetMobAction()->m_actionIdB8 == BAC_RECEIVE_GIANT || GetMobAction()->m_actionIdB8 == BAC_RECEIVE_GIANT_ALT) {
        return;
    }
    if (MobGetBodyKind(m_mob08) == 12) {
        MobPlayAction(m_mob08, (MobField<std::uint8_t>(m_mob08, 0x54) & 0x30) != 0 ? BAC_RECEIVE_GIANT_ALT
                                                                                   : BAC_RECEIVE_GIANT);
        return;
    }
    if (GetMobAction()->m_actionIdB8 != BAC_RECEIVE_LOOP && GetMobAction()->m_actionIdB8 != BAC_RECEIVE_RELEASE) {
        MobPlayAction(m_mob08, BAC_RECEIVE_START);
    }
}

// 0x140131770
int MobShareStateReceive::OnUpdate(float dt) {
    Command* command = MobField<Command*>(m_mob08, 0x4e8);
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (IsActionFinished(GetMobAction(), BAC_RECEIVE_RELEASE) ||
        IsActionFinished(GetMobAction(), BAC_RECEIVE_END_129) || IsActionFinished(GetMobAction(), BAC_BREAK_AWAY) ||
        IsActionFinished(GetMobAction(), BAC_RECEIVE_GIANT) ||
        IsActionFinished(GetMobAction(), BAC_RECEIVE_GIANT_ALT)) {
        next = CheckMovementOrIdle(0, 0);
        if (next != 0) {
            return next;
        }
    }
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    // Contact with the blast has to be gone for a sixth of a second (a third
    // online) before the fighter lets go, and back as long to hold on again.
    if (MobField<int>(m_mob08, 0x1f30) != 0) {
        m_freeTime2c = 0.0f;
        if (m_released28 == 1 && GetMobAction()->m_actionIdB8 == BAC_RECEIVE_RELEASE) {
            m_contactTime30 += dt;
            if (m_contactTime30 >= 1.0f / 6.0f) {
                m_contactTime30 = 0.0f;
                m_released28 = 0;
            }
        }
    } else {
        m_contactTime30 = 0.0f;
        m_freeTime2c += dt;
        int online = g_14157f0b0->IsOnline();
        if (IsContactOver(online, m_freeTime2c)) {
            m_released28 = 1;
        }
    }

    int hold = 1;
    int face = 0;
    MobAction* action = GetMobAction();
    int bacId = action->m_actionIdB8;
    float frame = FixedToFloat(action->GetCurrentLocalAnimFrame());
    switch (bacId) {
    case BAC_RECEIVE_LOOP:
        if (m_released28 != 0) {
            MobPlayAction(m_mob08, BAC_RECEIVE_RELEASE);
        } else if (command->vf05(BCM_BTN_JUMP) != 0 || command->vf05(BCM_BTN_GUARD) != 0) {
            MobPlayAction(m_mob08, BAC_BREAK_AWAY);
        } else if (command->vf05(BCM_BTN_LIGHT) != 0 || command->vf05(BCM_BTN_HEAVY) != 0) {
            MobPlayAction(m_mob08, BAC_RECEIVE_PUSH);
        }
        break;
    case BAC_RECEIVE_START:
        if (IsActionFinished(action, BAC_RECEIVE_START)) {
            MobPlayAction(m_mob08, BAC_RECEIVE_LOOP);
        }
        face = 1;
        break;
    case BAC_RECEIVE_PUSH:
        if (IsActionFinished(action, BAC_RECEIVE_PUSH) || static_cast<int>(frame) == 63) {
            if (m_released28 != 0) {
                MobPlayAction(m_mob08, BAC_RECEIVE_RELEASE);
            } else {
                MobPlayAction(m_mob08, BAC_RECEIVE_LOOP);
            }
        }
        break;
    case BAC_RECEIVE_GIANT:
    case BAC_RECEIVE_GIANT_ALT:
        break;
    case BAC_RECEIVE_RELEASE:
        if (m_released28 == 0) {
            MobPlayAction(m_mob08, BAC_RECEIVE_START);
        }
        hold = 0;
        break;
    default:
        hold = 0;
        break;
    }

    // Keep the fighter 11.5 units behind the contact point, facing it.
    Eva::EmVector delta = SubVec(MobField<Eva::EmVector>(m_mob08, 0x1d80), MobField<Eva::EmVector>(m_mob08, 0x1a70));
    Eva::EmVector dir = delta;
    if (IsNotEqual(delta, Eva::EmMathConst::vZero)) {
        Normalize3(dir);
        if (face != 0) {
            MobSetFaceDir(m_mob08, &dir, 0);
            if (MobGetBodyKind(m_mob08) != 12) {
                float pitch = 0.0f;
                DirToAngles(&dir, nullptr, &pitch, nullptr);
                pitch = AngleDelta(MobField<float>(m_mob08, 0x1cb8), pitch);
                MobSetPitch(m_mob08, -pitch, 0);
            }
        }
        if (hold != 0) {
            Mob* mob = m_mob08;
            Eva::EmVector pos;
            pos.v = _mm_sub_ps(_mm_loadu_ps(&MobField<float>(mob, 0x1d80)), _mm_mul_ps(_mm_set1_ps(11.5f), dir.v));
            MobField<Eva::EmVector>(mob, 0x1a70) = pos;
            MobField<float>(mob, 0x1a7c) = 1.0f;
        }
    }
    return 0;
}

// 0x140131be0
void MobShareStateReceive::Reset() {
    m_released28 = 0;
    m_freeTime2c = 0.0f;
    m_contactTime30 = 0.0f;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
