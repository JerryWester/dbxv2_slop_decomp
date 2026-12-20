#include "Game/Battle/MobShareStateJump.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Jump values of the character's parameters, at MobAction+0x48.
struct JumpParams {
    std::uint8_t m_pad00[0x24];
    float m_neutralSpeed24;    // +0x24 upward
    float m_neutralGravity28;  // +0x28
    float m_moveUpSpeed2c;     // +0x2c upward, forward and back jump
    float m_moveSpeed30;       // +0x30 along the ground
    float m_moveGravity34;     // +0x34
};

// The part of Mob this state uses.
struct JumpMob {
    std::uint8_t m_pad0000[0x54];
    std::uint32_t m_flags54;       // +0x0054 0x30 = airborne
    std::uint8_t m_pad0058[0x20];
    std::uint32_t m_flags78;       // +0x0078 0x1000 = cannot leave the ground
    std::uint8_t m_pad007c[0x384];
    Eva::EmVector m_pos400;        // +0x0400
    std::uint8_t m_pad0410[0x20];
    Eva::EmVector m_selfPos430;    // +0x0430
    Eva::EmVector m_targetPos440;  // +0x0440
    std::uint8_t m_pad0450[0x90];
    void* m_physics4e0;            // +0x04e0
    Command* m_command4e8;         // +0x04e8
    std::uint8_t m_pad04f0[0xddc];
    float m_riseHoldTime12cc;      // +0x12cc
    std::uint8_t m_pad12d0[0x7c0];
    Eva::EmVector m_velocity1a90;  // +0x1a90
    Eva::EmVector m_accel1aa0;     // +0x1aa0
    std::uint8_t m_pad1ab0[0x220];
    Eva::EmVector m_forward1cd0;   // +0x1cd0
    std::uint8_t m_pad1ce0[0x340];
    Mob* m_lockTarget2020;         // +0x2020
    std::uint8_t m_pad2028[0x10c];
    int m_lockMode2134;            // +0x2134
    std::uint8_t m_pad2138[0x604];
    int m_replayMode273c;          // +0x273c
    std::uint8_t m_pad2740[0x1c];
    std::uint16_t m_replayBac275c; // +0x275c
};
static_assert(offsetof(JumpMob, m_pos400) == 0x400, "JumpMob::m_pos400");
static_assert(offsetof(JumpMob, m_physics4e0) == 0x4e0, "JumpMob::m_physics4e0");
static_assert(offsetof(JumpMob, m_riseHoldTime12cc) == 0x12cc, "JumpMob::m_riseHoldTime12cc");
static_assert(offsetof(JumpMob, m_velocity1a90) == 0x1a90, "JumpMob::m_velocity1a90");
static_assert(offsetof(JumpMob, m_forward1cd0) == 0x1cd0, "JumpMob::m_forward1cd0");
static_assert(offsetof(JumpMob, m_lockTarget2020) == 0x2020, "JumpMob::m_lockTarget2020");
static_assert(offsetof(JumpMob, m_lockMode2134) == 0x2134, "JumpMob::m_lockMode2134");
static_assert(offsetof(JumpMob, m_replayMode273c) == 0x273c, "JumpMob::m_replayMode273c");
static_assert(offsetof(JumpMob, m_replayBac275c) == 0x275c, "JumpMob::m_replayBac275c");

extern "C" {
extern float g_jumpMaxTurn141487dc0;  // 0x141487dc0

int MobCheckGroundContact(Mob* mob, int arg);                                  // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                                       // 0x1400c3be0
std::uint64_t MobGetStatusFlags(Mob* mob);                                     // 0x1400c8b00
float MobGetGroundHeight(Mob* mob);                                            // 0x1400c8b40
int MobGetGuardMoveMode(Mob* mob);                                             // 0x1400c8bb0
Eva::EmVector* MobGetFrameMove(Mob* mob, Eva::EmVector* out);                  // 0x1400c9290
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);                  // 0x1400c96a0
int MobCheckTransformReset(Mob* mob, float value);                             // 0x1400d00c0
int IsMobLocal(Mob* mob);                                                      // 0x1400d0210
int IsMobRemote(Mob* mob);                                                     // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                                 // 0x1400d0ed0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);              // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                                 // 0x1400da800
void MobSetPitch(Mob* mob, float pitch, int flag);                             // 0x1400e7950
int MobHasLockOn(void* lockComp400, Mob* target);                              // 0x14010b2a0
int MobStateCheckJumpLanding(MobStateShareBase* state, int fromAir, float startY);  // 0x14011c120
int MobStateShouldTickTimer(MobStateShareBase* state);                         // 0x14011c190
int MobStateSelectLandingBac(MobStateShareBase* state, int table, int arg);    // 0x14011c230
int MobStateGetActionGroup(MobStateShareBase* state);                          // 0x14011c240
// The jump velocity after `time` seconds.
Eva::EmVector* MobStateGetJumpVelocity(MobStateShareBase* state, Eva::EmVector* out, float time);  // 0x14011c250
void MobStateMoveJump(MobStateShareBase* state, float dt, float time, int fromAir, float startY);  // 0x14011c360
int MobStateFilterBac(MobStateShareBase* state, int bacId);                    // 0x1400be0d0
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);            // 0x14011f340
Eva::EmVector* MobGetJumpDir(Eva::EmVector* outDir, Mob* mob, float maxTurn);  // 0x14011f410
void* GetPhysicsWorld(void* physics);                                          // 0x14013eff0
int RayCastWorld(void* world, const Eva::EmVector* from, const Eva::EmVector* to, int mask, void* filter,
                 Eva::EmVector* normal, int* hit);                             // 0x140143d10
int ClassifyRelativeDir4(const Eva::EmVector* dir, const Eva::EmVector* ref);  // 0x140278bd0
int MobCheckAltCancel(Mob* mob);                                               // 0x1402793e0
}

inline JumpMob* View(Mob* mob) { return reinterpret_cast<JumpMob*>(mob); }

// A remote fighter that replays the received animations.
inline bool IsMobReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && View(mob)->m_replayMode273c == 1; }

inline Mob* GetLockTarget(Mob* mob) {
    int mode = View(mob)->m_lockMode2134;
    if (mode >= 2) {
        return nullptr;
    }
    if (mode < 0) {
        return nullptr;
    }
    return View(mob)->m_lockTarget2020;
}

inline const JumpParams* GetJumpParams(MobAction* action) {
    return *reinterpret_cast<const JumpParams**>(reinterpret_cast<std::uint8_t*>(action) + 0x48);
}

inline float MobHeight(Mob* mob) {
    Eva::EmVector center;
    MobGetCenterPos(mob, &center);
    return center.y - MobGetGroundHeight(mob);
}

inline float VecX(__m128 v) { return _mm_cvtss_f32(v); }
inline float VecY(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(1, 1, 1, 1))); }
inline float VecZ(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2))); }
inline float VecW(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3))); }

inline float LengthSq(const Eva::EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }

}  // namespace

// 0x14012f270
void MobShareStateJump::OnEnter() {
    MobStateShareBase::OnEnter();
    m_fromAir2c = (View(m_mob08)->m_flags54 & 0x30u) != 0 && MobCheckTransformReset(m_mob08, -1.0f) == 0 ? 1 : 0;

    int bacId = MobStateSelectLandingBac(this, 0, 0);
    if (IsMobReplayed(m_mob08)) {
        int replayBac = View(m_mob08)->m_replayBac275c;
        int table;
        if (replayBac == MobStateSelectLandingBac(this, 5, 0) || replayBac == MobStateSelectLandingBac(this, 6, 0) ||
            replayBac == MobStateSelectLandingBac(this, 7, 0) || replayBac == MobStateSelectLandingBac(this, 9, 0)) {
            table = 5;
        } else if (replayBac == MobStateSelectLandingBac(this, 0xa, 0) ||
                   replayBac == MobStateSelectLandingBac(this, 0xb, 0) ||
                   replayBac == MobStateSelectLandingBac(this, 0xc, 0) ||
                   replayBac == MobStateSelectLandingBac(this, 0xe, 0)) {
            table = 0xa;
        } else {
            table = 0;
        }
        bacId = MobStateSelectLandingBac(this, table, 0);
    } else if (IsStickTilted(0.6f) != 0) {
        bacId = MobStateSelectLandingBac(this, 5, 0);
        if (IsTargetBeyondDistSq(-1.0f) == 0 &&
            MobHasLockOn(reinterpret_cast<std::uint8_t*>(m_mob08) + 0x400, GetLockTarget(m_mob08)) != 0) {
            Eva::EmVector tmp;
            Eva::EmVector input = *MobGetMoveInputDir(&tmp, m_mob08);
            __m128 diff = _mm_sub_ps(View(m_mob08)->m_targetPos440.v, View(m_mob08)->m_selfPos430.v);
            Eva::EmVector toTarget;
            toTarget.x = VecX(diff);
            toTarget.y = 0.0f;
            toTarget.z = VecZ(diff);
            toTarget.w = VecW(diff);
            if (ClassifyRelativeDir4(&toTarget, &input) == 1) {
                bacId = MobStateSelectLandingBac(this, 0xa, 0);
            }
        }
    }

    m_direction30 = 0;
    if (MobGetGuardMoveMode(m_mob08) != 0xc) {
        if (bacId == MobStateSelectLandingBac(this, 5, 0)) {
            m_direction30 = 1;
        } else if (bacId == MobStateSelectLandingBac(this, 0xa, 0)) {
            m_direction30 = 2;
        }
    }
    if (GetMobAction()->HasActionEntry(bacId) == 0) {
        MobSetAirborne(m_mob08);
        switch (m_direction30) {
        case 1:
            bacId = MobStateSelectLandingBac(this, 6, 0);
            break;
        case 2:
            bacId = MobStateSelectLandingBac(this, 0xb, 0);
            break;
        default:
            bacId = MobStateSelectLandingBac(this, 1, 0);
            break;
        }
    }
    MobPlayAction(m_mob08, bacId);

    if (m_direction30 == 1) {
        if (IsMobLocal(m_mob08) != 0) {
            Eva::EmVector tmp;
            Eva::EmVector dir = *MobGetJumpDir(&tmp, m_mob08, g_jumpMaxTurn141487dc0);
            MobSetFaceDir(m_mob08, &dir, 0);
        }
        Eva::EmVector velocity = View(m_mob08)->m_forward1cd0;
        velocity.x = -(velocity.x * GetJumpParams(GetMobAction())->m_moveSpeed30);
        velocity.z = -(velocity.z * GetJumpParams(GetMobAction())->m_moveSpeed30);
        velocity.y = GetJumpParams(GetMobAction())->m_moveUpSpeed2c;
        Eva::EmVector accel;
        accel.x = 0.0f;
        accel.y = GetJumpParams(GetMobAction())->m_moveGravity34;
        accel.z = 0.0f;
        accel.w = 1.0f;
        View(m_mob08)->m_velocity1a90 = velocity;
        View(m_mob08)->m_accel1aa0 = accel;
    } else if (m_direction30 == 2) {
        if (IsMobLocal(m_mob08) != 0) {
            Eva::EmVector tmp;
            const Eva::EmVector input = *MobGetMoveInputDir(&tmp, m_mob08);
            Eva::EmVector dir(-input.x, -input.y, -input.z, -input.w);
            MobSetFaceDir(m_mob08, &dir, 0);
        }
        Eva::EmVector velocity = View(m_mob08)->m_forward1cd0;
        velocity.x = velocity.x * GetJumpParams(GetMobAction())->m_moveSpeed30;
        velocity.z = velocity.z * GetJumpParams(GetMobAction())->m_moveSpeed30;
        velocity.y = GetJumpParams(GetMobAction())->m_moveUpSpeed2c;
        Eva::EmVector accel;
        accel.x = 0.0f;
        accel.y = GetJumpParams(GetMobAction())->m_moveGravity34;
        accel.z = 0.0f;
        accel.w = 1.0f;
        View(m_mob08)->m_velocity1a90 = velocity;
        View(m_mob08)->m_accel1aa0 = accel;
    } else {
        Eva::EmVector velocity;
        velocity.x = 0.0f;
        velocity.y = GetJumpParams(GetMobAction())->m_neutralSpeed24;
        velocity.z = 0.0f;
        velocity.w = 1.0f;
        Eva::EmVector accel;
        accel.x = 0.0f;
        accel.y = GetJumpParams(GetMobAction())->m_neutralGravity28;
        accel.z = 0.0f;
        accel.w = 1.0f;
        View(m_mob08)->m_velocity1a90 = velocity;
        View(m_mob08)->m_accel1aa0 = accel;
    }

    m_held28 = 1;
    {
        Eva::EmVector center;
        m_startY34 = MobGetCenterPos(m_mob08, &center)->y;
    }
    m_heldTime38 = 0.0f;
    MobSetPitch(m_mob08, 0.0f, 0);
}

// 0x14012f880
void MobShareStateJump::OnPostUpdate(float dt) {
    MobStateMoveJump(this, dt, m_stateTimer14, m_fromAir2c, m_startY34);
}

__forceinline void MobShareStateJump::Land(int table) {
    int bacId = MobStateSelectLandingBac(this, 4, table);
    if (m_fromAir2c == 0) {
        MobSetGrounded(m_mob08);
    } else if (MobCheckGroundContact(m_mob08, 0) != 0) {
        MobSetGrounded(m_mob08);
        m_fromAir2c = 0;
        bacId = MobStateFilterBac(this, bacId);
    }
    MobPlayAction(m_mob08, bacId);
}

// Something is in the way of this frame's move (ground jumps only).
__forceinline int MobShareStateJump::IsFallBlocked() {
    Eva::EmVector move;
    MobGetFrameMove(m_mob08, &move);
    JumpMob* mob = View(m_mob08);
    Eva::EmVector from = mob->m_pos400;
    Eva::EmVector to = mob->m_pos400 + move;
    int hitInfo = 0;
    Eva::EmVector normal = Eva::EmMathConst::vW;
    void* physics = mob->m_physics4e0;
    int hit = RayCastWorld(GetPhysicsWorld(physics), &from, &to, 0x1f, nullptr, &normal, &hitInfo);
    if (!(LengthSq(move) > 0.0f && hit != 0)) {
        return 0;
    }
    if (m_fromAir2c != 0) {
        return 0;
    }
    return 1;
}

// 0x14012f8b0
int MobShareStateJump::OnUpdate(float dt) {
    int table = MobStateGetActionGroup(this);
    m_held28 = View(m_mob08)->m_command4e8->vf15();
    if (m_held28 != 0) {
        m_heldTime38 = dt + m_heldTime38;
    } else {
        m_heldTime38 = 0.0f;
    }
    if (!IsMobReplayed(m_mob08) && MobStateShouldTickTimer(this) != 0) {
        m_stateTimer14 += dt;
    }

    int next = CheckCancelTransition();
    if (next != 0 &&
        (next != MOB_STATE_JUMP || (MobCheckGroundContact(m_mob08, 0) != 0 && MobCheckAltCancel(m_mob08) == 0 &&
                                    (MobGetStatusFlags(m_mob08) & 0x10u) == 0))) {
        return next;
    }
    if (CanEnterFall() != 0) {
        return MOB_STATE_FALL;
    }
    if ((View(m_mob08)->m_flags78 & 0x1000u) == 0) {
        float holdTime = View(m_mob08)->m_riseHoldTime12cc;
        if (!(holdTime > 0.0f)) {
            holdTime = 0.2f;
        }
        if (holdTime < m_heldTime38) {
            return MOB_STATE_RISE;
        }
    }

    if (GetMobAction()->IsActionAnimFinished(table + 4) != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    if (GetMobAction()->IsActionAnimFinished(table) != 0) {
        MobSetAirborne(m_mob08);
        MobPlayAction(m_mob08, MobStateSelectLandingBac(this, 1, table));
        return 0;
    }
    if (GetMobAction()->IsActionAnimFinished(table + 3) != 0) {
        Land(table);
        return 0;
    }

    if (GetMobAction()->IsCurrentActionInTable(table + 2) != 0 &&
        GetMobAction()->HasActionEntry(MobStateSelectLandingBac(this, 3, table)) != 0) {
        Mob* mob = m_mob08;
        float height = m_fromAir2c != 0 ? MobGetCenterPos(mob, &Eva::EmVector())->y - m_startY34 -
                                              MobStateGetJumpVelocity(this, &Eva::EmVector(), m_stateTimer14)->y
                                        : MobHeight(mob) - MobStateGetJumpVelocity(this, &Eva::EmVector(), m_stateTimer14)->y;
        if (height < 2.5f && MobStateGetJumpVelocity(this, &Eva::EmVector(), m_stateTimer14)->y <= -0.1f) {
            MobPlayAction(m_mob08, MobStateSelectLandingBac(this, 3, table));
            return 0;
        }
    }

    if (GetMobAction()->IsCurrentActionInTable(table + 2) != 0) {
        int blocked = IsFallBlocked();
        if (MobStateCheckJumpLanding(this, m_fromAir2c, m_startY34) != 0 || blocked != 0) {
            Land(table);
        }
    } else if (GetMobAction()->IsActionAnimFinished(table + 1) != 0) {
        MobPlayAction(m_mob08, MobStateSelectLandingBac(this, 2, table));
    }
    return 0;
}

// 0x14012fd30
void MobShareStateJump::Reset() {
    m_held28 = 1;
    m_fromAir2c = 0;
    m_direction30 = 0;
    m_startY34 = 0.0f;
    m_heldTime38 = 0.0f;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
