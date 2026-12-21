#include "Game/Battle/MobShareStateLockSkill.h"

#include <cmath>
#include <cstring>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

// The two sides of a lock skill (a grab: both fighters play linked actions).

namespace {

// The lock skill link at Mob+0xa10.
struct LockLink {
    Mob* m_mob00;                  // +0x00
    void* m_pad08;                 // +0x08
    Mob* m_attacker10;             // +0x10 (Mob+0xa20)
    void* m_pad18;                 // +0x18
    Mob* m_victim20;               // +0x20 (Mob+0xa30)
    std::uint8_t m_pad28[0x88];
    int m_nextBacB0;               // +0xb0 (Mob+0xac0), next linked action, negative at the end
    int m_endStateB4;              // +0xb4 (Mob+0xac4), 0 idle, 1 bounce, 2 down
    unsigned int m_stepFlagsB8;    // +0xb8 (Mob+0xac8)
    std::uint8_t m_padbc[0x18];
    float m_stunFramesD4;          // +0xd4 (Mob+0xae4)
    int m_applyStunD8;             // +0xd8 (Mob+0xae8)

    void Begin();                  // 0x14010db00 (GUESS: names)
    void End();                    // 0x14010d430
    unsigned int Update();         // 0x14010d620, 0 while the current action goes on
};

// Step flags (GUESS: names).
const unsigned int LOCK_STEP_TURN_AROUND = 0x4;
const unsigned int LOCK_STEP_READY1 = 0x8;
const unsigned int LOCK_STEP_READY2 = 0x10;
const unsigned int LOCK_STEP_RESET_MOTION = 0x20;
const unsigned int LOCK_STEP_THROW_AT_TARGET = 0x8000;

const unsigned int MOB_FLAG54_THROWN = 0x1000;

struct LockAura;

struct LockBody {
    void SetMotionParam10(float v) {
        typedef void (__fastcall *Fn)(LockBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x10 / 8])(this, v);
    }
    float GetHeightScale() {  // GUESS: name
        typedef float (__fastcall *Fn)(LockBody*);
        return reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x308 / 8])(this);
    }
};

struct LockSound {
    void Func17540();  // 0x140117540
};

extern "C" {
extern void* g_141568368;  // vfx manager
extern void* g_14157f980;  // camera effect manager
extern const float g_forward140f62cb0[4];  // (0, 0, -1)

void sub_140963930(void* manager, MobVfxOwner* owner, unsigned int mask, int arg3);
void sub_14079c2e0(void* manager, MobVfxOwner* owner);
void MobClearStepFlags(Mob* mob, int arg);                         // 0x1400c30d0
void MobPlayAction(Mob* mob, int bacId);                           // 0x1400c3be0
const char* MobGetSkillShortName(Mob* mob);                        // 0x1400c86f0
int MobGetSkillSlotKind(Mob* mob);                                 // 0x1400c87a0
int MobCheckTransformReset(Mob* mob, float value);                 // 0x1400d00c0
void MobSetGrounded(Mob* mob);                                     // 0x1400d0ed0
void MobNotifySkillHit(Mob* mob, int index, int victim, int kind, int slot, unsigned short arg);  // 0x1400d25f0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
void MobSetPosition(Mob* mob, const Eva::EmVector* pos, int flag);  // 0x1400d9290
void MobSetFlag1f34(Mob* mob, int value);                          // 0x1400d9600
void MobAuraUpdate810(LockAura* aura);                             // 0x140102810
void MobStopLoopVfx(Mob* mob);                                     // 0x140105290
int IsTargetMobAlive(Mob* mob);                                    // 0x1402798f0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline LockLink* GetLink(Mob* mob) {
    return &MobField<LockLink>(mob, 0xa10);
}
// The connecting hits of the basic throws (GUESS).
inline bool IsBasicThrowHit(int bac) {
    return bac == 600 || bac == 605 || bac == 610 || bac == 620 || bac == 630;
}
inline bool HasPair(Mob* a, Mob* b) {
    return a != nullptr && b != nullptr;
}
// Janemba's two warp-throw skills (short names JBK and JBR; GUESS).
__forceinline bool IsJanembaLockSkill(Mob* attacker) {
    int kind = MobGetSkillSlotKind(attacker);
    const char* name = MobGetSkillShortName(attacker);
    return name != nullptr && kind == 1 && (std::strcmp(name, "JBK") == 0 || std::strcmp(name, "JBR") == 0);
}
inline Mob* LockTargetOrNull(Mob* mob) {
    return MobField<unsigned int>(mob, 0x2134) <= 1 ? MobField<Mob*>(mob, 0x2020) : nullptr;
}
inline Eva::EmVector RootPos(Mob* mob) {
    Eva::EmVector pos;
    pos.v = _mm_loadu_ps(&MobField<float>(mob, 0x430));
    return pos;
}
inline float Dot3(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.y * b.y + a.x * b.x + a.z * b.z;
}
inline float Normalize3(Eva::EmVector& v) {
    float length = std::sqrt(Dot3(v, v));
    if (length != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / length));
    }
    return length;
}
__forceinline void FaceBackwards(Mob* mob, int flag) {
    const Eva::EmVector& cur = mob->GetDir1cd0();
    Eva::EmVector dir(-cur.x, -cur.y, -cur.z, -cur.w);
    MobSetFaceDir(mob, &dir, flag);
}

// Throws the mob at the fighter its attacker is locked on to, if that fighter
// stands in a narrow cone (3 to 40 units ahead, sideways within 1/20 of the way).
__forceinline void ThrowAtLockTarget(Mob* mob) {
    Mob* attacker = GetLink(mob)->m_attacker10;
    if (attacker == nullptr) {
        return;
    }
    Mob* target = LockTargetOrNull(attacker);
    if (target == nullptr || mob == target) {
        return;
    }
    const Eva::EmMatrix& world = MobField<Eva::EmMatrix>(attacker, 0x470);
    Eva::EmVector ahead;
    ahead.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(g_forward140f62cb0[0]), world.r[0]),
                                               _mm_mul_ps(_mm_set1_ps(g_forward140f62cb0[1]), world.r[1])),
                                    _mm_mul_ps(_mm_set1_ps(g_forward140f62cb0[2]), world.r[2])),
                         world.r[3]);
    Normalize3(ahead);
    Eva::EmVector start;
    start.v = _mm_add_ps(RootPos(mob).v, _mm_mul_ps(_mm_set1_ps(3.0f), ahead.v));
    Eva::EmVector end;
    end.v = _mm_add_ps(RootPos(mob).v, _mm_mul_ps(_mm_set1_ps(40.0f), ahead.v));
    Eva::EmVector dir = end - start;
    float length = Normalize3(dir);
    Eva::EmVector toTarget = RootPos(target) - start;
    float along = Dot3(dir, toTarget);
    if (along < 0.0f || along > length) {
        return;
    }
    Eva::EmVector cross(dir.y * toTarget.z - dir.z * toTarget.y, dir.z * toTarget.x - dir.x * toTarget.z,
                        dir.x * toTarget.y - dir.y * toTarget.x, dir.w);
    if (std::sqrt(Dot3(cross, cross)) * length * (0.05f / along) > 1.0f) {
        return;
    }

    Eva::EmVector delta = RootPos(target) - RootPos(mob);
    float ratio = Dot3(delta, delta) * (1.0f / 900.0f);
    ratio = ratio < 0.0f ? 0.0f : (ratio < 1.0f ? ratio : 1.0f);
    float frames = ratio * 30.0f + 10.0f;
    const float gravity = -0.0045f;
    Eva::EmVector accel;
    accel.x = 0.0f;
    accel.z = 0.0f;
    accel.w = 1.0f;
    accel.y = gravity;
    float rate = 1.0f / frames;
    Eva::EmVector velocity = delta;
    velocity.x = rate * delta.x;
    velocity.z = rate * delta.z;
    velocity.y = rate * delta.y - frames * (gravity * 0.5f);
    MobField<Eva::EmVector>(mob, 0x1a90) = velocity;
    MobField<Eva::EmVector>(mob, 0x1aa0) = accel;
}

}  // namespace

int IsMobOffGround(Mob* mob);
int UpdateLockSteps(MobStateShareBase* state, float dt);
void StopLockEffects(MobStateShareBase* state);

// 0x1401302d0
void MobShareStateLockSkill::OnExit() {
    GetLink(m_mob08)->End();
}

// 0x1401302e0
void MobShareStateLockSkillDamage::OnExit() {
    GetLink(m_mob08)->End();
    if (m_released50 == 0) {
        MobClearStepFlags(m_mob08, 0);
        MobSetFaceDir(m_mob08, &m_startDir40, 1);
    }
    StopLockEffects(this);
}

// 0x140130330
void MobShareStateLockSkill::OnEnter() {
    MobStateShareBase::OnEnter();
    if (IsBasicThrowHit(MobField<int>(m_mob08, 0x1288))) {
        Mob* victim = GetLink(m_mob08)->m_victim20;
        if (victim != nullptr) {
            MobNotifySkillHit(m_mob08, m_mob08->GetIndex(), victim->GetIndex(), 3, -1, 0);
        }
    }
    unsigned int kind = MobGetSkillSlotKind(m_mob08);
    int slot = reinterpret_cast<MobAction*>(&MobField<std::uint8_t>(m_mob08, 0x11d0))->GetActiveSkillSlot();
    if (kind <= 1) {
        int hitKind = kind == 0 ? 4 : (kind == 1 ? 5 : 0);
        Mob* victim = GetLink(m_mob08)->m_victim20;
        if (victim != nullptr) {
            MobNotifySkillHit(m_mob08, m_mob08->GetIndex(), victim->GetIndex(), hitKind, slot, 0);
        }
    }
    m_janembaSkill28 = 0;
    Mob* attacker = GetLink(m_mob08)->m_attacker10;
    if (attacker != nullptr && IsJanembaLockSkill(attacker)) {
        m_janembaSkill28 = 1;
    }
    GetLink(m_mob08)->Begin();
}

// 0x140130490
void MobShareStateLockSkillDamage::OnEnter() {
    MobStateShareBase::OnEnter();
    MobClearStepFlags(m_mob08, 0);
    m_startDir40 = m_mob08->GetDir1cd0();
    m_released50 = 0;
    m_time54 = 0.0f;
    m_stunSet28 = 0;
    m_stunApplied2c = 0;
    GetLink(m_mob08)->Begin();
    MobSetFlag1f34(m_mob08, 0);
    MobField<LockSound*>(m_mob08, 0x9d8)->Func17540();

    unsigned int* hit = &MobField<unsigned int>(m_mob08, 0x1d94);
    if (hit == nullptr || (hit[0x64 / 4] & 0x20000000) == 0) {
        Mob* attacker = GetLink(m_mob08)->m_attacker10;
        Mob* victim = GetLink(m_mob08)->m_victim20;
        if (HasPair(attacker, victim)) {
            int mode = MobField<int>(victim, 0x40);
            if (mode == 0 || mode == 3) {
                // Lift both fighters so a taller victim does not sink in.
                float attackerScale = MobField<LockBody*>(attacker, 0x4d8)->GetHeightScale();
                float victimScale = MobField<LockBody*>(victim, 0x4d8)->GetHeightScale();
                if (attackerScale < victimScale) {
                    Eva::EmVector attackerPos = attacker->GetPos1a70();
                    Eva::EmVector victimPos = victim->GetPos1a70();
                    float rate = IsMobOffGround(attacker) != 0 ? 0.1f : 1.0f;
                    float lift = (victimScale - 1.0f) * rate;
                    attackerPos.y += lift;
                    victimPos.y += lift;
                    MobSetPosition(attacker, &attackerPos, 0);
                    MobSetPosition(victim, &victimPos, 0);
                }
            }
        }
    }
    m_janembaSkill30 = 0;
    Mob* attacker = GetLink(m_mob08)->m_attacker10;
    if (attacker != nullptr && IsJanembaLockSkill(attacker)) {
        m_janembaSkill30 = 1;
    }
}

// 0x1401306b0: 1 when the mob is in the air and off the ground.
int IsMobOffGround(Mob* mob) {
    if ((MobField<unsigned int>(mob, 0x54) & 0x30) != 0 && MobCheckTransformReset(mob, -1.0f) == 0) {
        return 1;
    }
    return 0;
}

// 0x1401306e0
int MobShareStateLockSkill::OnUpdate(float dt) {
    int next = UpdateLockSteps(this, dt);
    Mob* attacker = GetLink(m_mob08)->m_attacker10;
    int nextBac = GetLink(m_mob08)->m_nextBacB0;
    Mob* victim = GetLink(m_mob08)->m_victim20;
    if (IsTargetMobAlive(attacker) == 0 || IsTargetMobAlive(victim) == 0 ||
        (MobField<std::uint8_t>(attacker, 0x68) & 1) != 0 || (MobField<std::uint8_t>(victim, 0x68) & 1) != 0) {
        StopLockEffects(this);
        return MOB_STATE_DOWN_RECOVERY;
    }
    if (m_janembaSkill28 != 0 && nextBac < 0 && m_mob08->vf62() != 0 && IsMobOffGround(m_mob08) != 0) {
        return MOB_STATE_FLOAT_DOWN;
    }
    if (MobField<unsigned int>(attacker, 0x1288) <= 6) {
        next = MOB_STATE_DOWN_RECOVERY;
    }
    return next;
}

// 0x1401307b0: runs the linked actions; the next state, or 0 to go on.
int UpdateLockSteps(MobStateShareBase* state, float dt) {
    int next = state->CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    unsigned int flags = GetLink(state->m_mob08)->m_stepFlagsB8;
    int nextBac = GetLink(state->m_mob08)->m_nextBacB0;
    unsigned int done = GetLink(state->m_mob08)->Update();
    if ((flags & LOCK_STEP_THROW_AT_TARGET) != 0 && (MobField<unsigned int>(state->m_mob08, 0x54) & MOB_FLAG54_THROWN) == 0) {
        MobField<Eva::EmVector>(state->m_mob08, 0x1a90) = Eva::EmMathConst::vZero;
        MobField<Eva::EmVector>(state->m_mob08, 0x1aa0) = Eva::EmMathConst::vZero;
        MobField<unsigned int>(state->m_mob08, 0x54) |= MOB_FLAG54_THROWN;
        ThrowAtLockTarget(state->m_mob08);
    }
    if (done == 0) {
        return 0;
    }
    if ((done & 0x180) != 0) {
        MobSetGrounded(state->m_mob08);
    }
    if ((flags & LOCK_STEP_TURN_AROUND) != 0) {
        FaceBackwards(state->m_mob08, 0);
    }
    if ((flags & LOCK_STEP_READY1) != 0) {
        MobField<int>(state->m_mob08, 0x8c) = 1;
    } else if ((flags & LOCK_STEP_READY2) != 0) {
        MobField<int>(state->m_mob08, 0x8c) = 2;
    }
    if (nextBac < 0) {
        switch (GetLink(state->m_mob08)->m_endStateB4) {
        case 0:
            return MOB_STATE_FW;
        case 1:
            return MOB_STATE_BOUND;
        case 2:
            return MOB_STATE_DOWN;
        }
        return MOB_STATE_FW;
    }
    MobPlayAction(state->m_mob08, nextBac);
    if ((flags & LOCK_STEP_RESET_MOTION) != 0) {
        LockBody* body = MobField<LockBody*>(state->m_mob08, 0x4d8);
        if (body != nullptr) {
            body->SetMotionParam10(dt);
        }
    }
    return 0;
}

// 0x140130d10
int MobShareStateLockSkillDamage::OnUpdate(float dt) {
    int next = UpdateLockSteps(this, dt);
    Mob* attacker = GetLink(m_mob08)->m_attacker10;
    int nextBac = GetLink(m_mob08)->m_nextBacB0;
    Mob* victim = GetLink(m_mob08)->m_victim20;
    if (IsTargetMobAlive(attacker) == 0 || IsTargetMobAlive(victim) == 0 ||
        (MobField<std::uint8_t>(attacker, 0x68) & 1) != 0 || (MobField<std::uint8_t>(victim, 0x68) & 1) != 0) {
        MobClearStepFlags(m_mob08, 0);
        MobSetFaceDir(m_mob08, &m_startDir40, 1);
        StopLockEffects(this);
        m_released50 = 1;
        return MOB_STATE_DOWN_RECOVERY;
    }
    if (m_janembaSkill30 != 0 && nextBac < 0 && m_mob08->vf62() != 0) {
        if (IsMobOffGround(m_mob08) != 0) {
            m_released50 = 1;
            return MOB_STATE_FLOAT_DOWN;
        }
        m_released50 = 1;
        return MOB_STATE_KUZURE_DOWN;
    }

    if (nextBac < 0) {
        if (m_stunApplied2c == 0 || GetLink(m_mob08)->m_applyStunD8 == 1) {
            if (m_stunSet28 == 0) {
                MobField<float>(m_mob08, 0x1e3c) = 60.0f;
                m_stunSet28 = 1;
            }
            if (GetLink(m_mob08)->m_stunFramesD4 >= 0.0f) {
                MobField<float>(m_mob08, 0x1e3c) = GetLink(m_mob08)->m_stunFramesD4;
                m_stunApplied2c = 1;
            }
            GetLink(m_mob08)->m_applyStunD8 = 0;
        }
        MobSetFlag1f34(m_mob08, 1);
        m_released50 = 1;
        if (CanEnterAction() != 0) {
            StopLockEffects(this);
            m_released50 = 1;
            return MOB_STATE_DOWN_RECOVERY;
        }
    } else {
        if (m_stunApplied2c == 0 || GetLink(m_mob08)->m_applyStunD8 == 1) {
            if (GetLink(m_mob08)->m_stunFramesD4 >= 0.0f) {
                MobField<float>(m_mob08, 0x1e3c) = GetLink(m_mob08)->m_stunFramesD4;
                m_stunApplied2c = 1;
            }
            GetLink(m_mob08)->m_applyStunD8 = 0;
        }
        if (m_stunApplied2c != 0) {
            MobSetFlag1f34(m_mob08, 1);
            m_released50 = 1;
            if (CanEnterAction() != 0) {
                StopLockEffects(this);
                m_released50 = 1;
                return MOB_STATE_DOWN_RECOVERY;
            }
        }
    }

    m_time54 += dt * 60.0f;
    if (m_time54 >= 2.0f && m_mob08->vf77(-1) != 0) {
        m_released50 = 1;
    }
    if (MobField<unsigned int>(victim, 0x1288) <= 6) {
        // The victim is already idle again: end the lock here.
        StopLockEffects(this);
        Mob* target = LockTargetOrNull(m_mob08);
        if (target != nullptr && MobField<float>(m_mob08, 0x1ce0) == MobField<float>(target, 0x1ce0)) {
            FaceBackwards(m_mob08, 1);
        }
        m_released50 = 1;
        return MOB_STATE_DOWN_RECOVERY;
    }
    if (next != 0) {
        m_released50 = 1;
    }
    return next;
}

// 0x140131000
void StopLockEffects(MobStateShareBase* state) {
    sub_140963930(g_141568368, state->m_mob08->GetVfxOwner(), 0x10e5, -1);
    sub_14079c2e0(g_14157f980, state->m_mob08->GetVfxOwner());
    LockAura* aura = MobField<LockAura*>(state->m_mob08, 0xa00);
    if (aura != nullptr && ((MobField<std::uint8_t>(state->m_mob08, 0xb0) & 0x10) != 0 ||
                            *reinterpret_cast<int*>(reinterpret_cast<std::uint8_t*>(aura) + 0xc) >= 0)) {
        MobAuraUpdate810(aura);
    }
    if ((MobField<std::uint8_t>(state->m_mob08, 0x68) & 1) != 0) {
        MobStopLoopVfx(state->m_mob08);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
