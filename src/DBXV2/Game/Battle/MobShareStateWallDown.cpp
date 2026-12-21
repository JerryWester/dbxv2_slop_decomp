#include "Game/Battle/MobShareStateWallDown.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Wall actions (GUESS: names).
enum WallBac {
    BAC_WALL_STICK_BACK = 0xab,
    BAC_WALL_FALL_BACK = 0xac,
    BAC_WALL_STICK_FRONT = 0xad,
    BAC_WALL_FALL_FRONT = 0xae,
};

extern "C" {
int MobCheckGroundContact(Mob* mob, int arg);                      // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                           // 0x1400c3be0
int IsMobRemote(Mob* mob);                                         // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                     // 0x1400d0ed0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
void MobSetPitch(Mob* mob, float pitch, int flag);                 // 0x1400e7950
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline int IsFront(int bac) {
    switch (bac) {
    case BAC_WALL_STICK_FRONT:
    case BAC_WALL_FALL_FRONT:
        return 1;
    }
    return 0;
}
inline int GetStickAction(int bac) {
    switch (bac) {
    case BAC_WALL_STICK_FRONT:
    case BAC_WALL_FALL_FRONT:
        return BAC_WALL_STICK_FRONT;
    }
    return BAC_WALL_STICK_BACK;
}
inline int GetFallAction(int bac) {
    switch (bac) {
    case BAC_WALL_STICK_FRONT:
    case BAC_WALL_FALL_FRONT:
        return BAC_WALL_FALL_FRONT;
    }
    return BAC_WALL_FALL_BACK;
}

inline Eva::EmVector Scale(float s, Eva::EmVector v) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}
inline Eva::EmVector Add(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}
inline Eva::EmVector Integrate(const Eva::EmVector& p, const Eva::EmVector& v, const Eva::EmVector& a, float t) {
    const Eva::EmVector& half = Scale(0.5f, a);
    Eva::EmVector once = Scale(t, half);
    Eva::EmVector rise = Scale(t, v);
    const Eva::EmVector& fall = Scale(t, once);
    Eva::EmVector sum = Add(rise, fall);
    return Add(p, sum);
}

}  // namespace

// 0x14013a090
void MobShareStateWallDown::OnEnter() {
    MobStateShareBase::OnEnter();
    int bac;
    if (MobField<int>(m_mob08, 0x8c) == 1) {
        bac = BAC_WALL_STICK_BACK;
    } else {
        bac = BAC_WALL_STICK_FRONT;
        const Eva::EmVector& face = MobField<Eva::EmVector>(m_mob08, 0x1cd0);
        Eva::EmVector dir(-face.x, -face.y, -face.z, -face.w);
        MobSetFaceDir(m_mob08, &dir, 1);
    }
    // The fighter falls off the wall the other way round.
    if (MobField<int>(m_mob08, 0x8c) == 1) {
        MobField<int>(m_mob08, 0x8c) = 2;
    } else if (MobField<int>(m_mob08, 0x8c) == 2) {
        MobField<int>(m_mob08, 0x8c) = 1;
    }
    MobPlayAction(m_mob08, bac);
    MobField<Eva::EmVector>(m_mob08, 0x1a90) = Eva::EmMathConst::vZero;
    MobField<Eva::EmVector>(m_mob08, 0x1aa0) = Eva::EmMathConst::vZero;
    MobSetPitch(m_mob08, 0.0f, 0);
}

// 0x14013a1a0
void MobShareStateWallDown::OnPostUpdate(float dt) {
    int bac = GetMobAction()->m_actionIdB8;
    MobAction* action = GetMobAction();
    if (GetStickAction(bac) != action->m_actionIdB8) {
        Eva::EmVector pos = MobField<Eva::EmVector>(m_mob08, 0x1a70);
        pos = Integrate(pos, GetJumpVelocity(m_stateTimer14), GetJumpAccel(), dt * 60.0f);
        pos.w = 1.0f;
        SetPosition(pos);
    }
}

// 0x14013a290
int MobShareStateWallDown::OnUpdate(float dt) {
    if (!IsRemoteControlled(m_mob08)) {
        int bac = GetMobAction()->m_actionIdB8;
        bool isBack = static_cast<unsigned int>(bac - BAC_WALL_STICK_FRONT) > 1u;
        int current = GetMobAction()->m_actionIdB8;
        MobAction* playing = GetMobAction();
        if (GetStickAction(current) != playing->m_actionIdB8) {
            m_stateTimer14 += dt;
        }
        int next = CheckCancelTransition();
        if (next != 0) {
            return next;
        }
        MobAction* falling = GetMobAction();
        int fall = isBack ? BAC_WALL_FALL_BACK : BAC_WALL_FALL_FRONT;
        if (fall == falling->m_actionIdB8 && MobCheckGroundContact(m_mob08, 0)) {
            MobSetGrounded(m_mob08);
            return (MobField<uint32_t>(m_mob08, 0x1df8) & 0x800000) != 0 ? MOB_STATE_DOWN : MOB_STATE_BOUND;
        }
        MobAction* action = GetMobAction();
        int stick = isBack ? BAC_WALL_STICK_BACK : BAC_WALL_STICK_FRONT;
        if (stick == action->m_actionIdB8 && action->IsCurrentAnimFinished()) {
            MobPlayAction(m_mob08, fall);
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
