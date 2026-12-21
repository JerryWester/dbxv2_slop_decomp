#include "Game/Battle/MobShareStateUltComb.h"
#include <cstddef>
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateTuning.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAC_ULT_COMB_CALL = 0x898;
const int BAC_ULT_COMB_START = 0x899;  // GUESS: name; stops the movement

// Jump values of the character's parameters, at MobAction+0x48.
struct JumpParams {
    std::uint8_t m_pad00[0x24];
    float m_neutralSpeed24;    // +0x24 upward
    float m_neutralGravity28;  // +0x28
    float m_moveUpSpeed2c;     // +0x2c upward, forward and back jump
    float m_moveSpeed30;       // +0x30 along the ground
    float m_moveGravity34;     // +0x34
};

struct UltCombMotion {
    std::uint8_t m_pad00[0x44];
    float m_blendRate44;  // +0x44
    std::uint8_t m_pad48[0x34];
    float m_blend7c;      // +0x7c
};

struct UltCombBody {
    void SetStickTilt298(float v) {
        typedef void (__fastcall *Fn)(UltCombBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x298 / 8])(this, v);
    }
    UltCombMotion* GetMotion340(int layer) {
        typedef UltCombMotion* (__fastcall *Fn)(UltCombBody*, int);
        return reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x340 / 8])(this, layer);
    }
};

// Lock-on component at Mob+0x1fd0.
struct UltCombLockOn {
    std::uint8_t m_pad000[0x50];
    Mob* m_target050;  // +0x050
    int m_unk058;      // +0x058
    std::uint8_t m_pad05c[0x108];
    int m_mode164;     // +0x164
    std::uint8_t m_pad168[8];
    int m_unk170;      // +0x170
    int m_pad174;

    static UltCombLockOn* Of(Mob* mob) {
        return reinterpret_cast<UltCombLockOn*>(reinterpret_cast<std::uint8_t*>(mob) + 0x1fd0);
    }
    // A fighter cannot target itself.
    void SetTarget(Mob* target, Mob* owner) {
        m_mode164 = -1;
        m_target050 = target;
        if (owner == target) {
            m_unk058 = -1;
            Of(target)->m_unk170 = 0;
        } else {
            m_unk058 = 0;
        }
    }
};

// The team ultimate in progress.
struct UltCombController {
    int IsActive();            // 0x14017ac20
    void Leave(int mobIndex);  // 0x14017b440 (GUESS: name)
};
struct UltCombBattleManager {
    std::uint8_t m_pad0000[0x4c80];
    UltCombController m_ultComb4c80;  // +0x4c80
};

extern "C" {
extern UltCombBattleManager* g_battleManager1415681c0;  // 0x1415681c0
extern float g_idleLandHeight1415807cc;                 // 0x1415807cc
extern float g_jumpMaxTurn141487e84;                    // 0x141487e84
extern float g_idleLandPitch141487e78;                  // 0x141487e78
extern float g_idleTiltMax141487e7c;                    // 0x141487e7c
extern float g_idleTiltMin141487e80;                    // 0x141487e80
extern const float g_riseHoldHeight140f6e508;           // 0x140f6e508 (1.0)

void ComputeMotionBlendParams(float* outBlend, float* rate);                   // 0x1400bdc80
int MobStateFilterBac(MobStateShareBase* state, int bacId);                    // 0x1400be0d0
int MobCheckGroundContact(Mob* mob, int arg);                                  // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                                       // 0x1400c3be0
std::uint64_t MobGetStatusFlags(Mob* mob);                                     // 0x1400c8b00
float MobGetGroundHeight(Mob* mob);                                            // 0x1400c8b40
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);                  // 0x1400c96a0
int MobCheckHeight(Mob* mob, float minHeight);                                 // 0x1400d0030
int MobCheckTransformReset(Mob* mob, float value);                             // 0x1400d00c0
int IsMobLocal(Mob* mob);                                                      // 0x1400d0210
int IsMobRemote(Mob* mob);                                                     // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                                 // 0x1400d0ed0
void MobUpdateLockOn(Mob* mob);                                                // 0x1400d6f60 (GUESS: name)
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);              // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                                 // 0x1400da800
void MobSetPitch(Mob* mob, float pitch, int flag);                             // 0x1400e7950
int MobHasLockOn(void* lockComp400, Mob* target);                              // 0x14010b2a0
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);            // 0x14011f340
Eva::EmVector* MobGetJumpDir(Eva::EmVector* outDir, Mob* mob, float maxTurn);  // 0x14011f410
float WrapAngleRad(float angle);                                               // 0x140278b00
int ClassifyRelativeDir4(const Eva::EmVector* dir, const Eva::EmVector* ref);  // 0x140278bd0
}

// The part of Mob this state uses.
struct UltCombMob {
    std::uint8_t m_pad0000[0x44];
    int m_index44;                 // +0x0044
    std::uint8_t m_pad0048[0xc];
    std::uint32_t m_flags54;       // +0x0054 0x30 = airborne, 0x200 = strafing, 0x1000 = own velocity
    std::uint8_t m_pad0058[0x20];
    std::uint32_t m_flags78;       // +0x0078 0x1000 = cannot leave the ground
    std::uint8_t m_pad007c[8];
    int m_frameStep84;             // +0x0084
    std::uint8_t m_pad0088[0x78];
    float m_health100;             // +0x0100
    std::uint8_t m_pad0104[0x32c];
    Eva::EmVector m_selfPos430;    // +0x0430
    Eva::EmVector m_targetPos440;  // +0x0440
    std::uint8_t m_pad0450[0x88];
    UltCombBody* m_body4d8;        // +0x04d8
    std::uint64_t m_pad04e0;
    Command* m_command4e8;         // +0x04e8
    std::uint8_t m_pad04f0[0xd98];
    int m_actionId1288;            // +0x1288
    std::uint8_t m_pad128c[0x804];
    Eva::EmVector m_velocity1a90;  // +0x1a90
    Eva::EmVector m_accel1aa0;     // +0x1aa0
    std::uint8_t m_pad1ab0[0x208];
    float m_pitch1cb8;             // +0x1cb8
    float m_tilt1cbc;              // +0x1cbc
    std::uint8_t m_pad1cc0[0x10];
    Eva::EmVector m_forward1cd0;   // +0x1cd0
    std::uint8_t m_pad1ce0[0x14];
    std::uint32_t m_flags1cf4;     // +0x1cf4
    std::uint8_t m_pad1cf8[0x2d8];
    UltCombLockOn m_lockOn1fd0;    // +0x1fd0
    std::uint8_t m_pad2148[0x5f4];
    int m_replayMode273c;          // +0x273c
    std::uint8_t m_pad2740[0x1c];
    std::uint16_t m_replayBac275c; // +0x275c
    std::uint8_t m_pad275e[0x16];
    std::uint32_t m_replayInput2774;  // +0x2774
};
static_assert(offsetof(UltCombMob, m_health100) == 0x100, "UltCombMob::m_health100");
static_assert(offsetof(UltCombMob, m_command4e8) == 0x4e8, "UltCombMob::m_command4e8");
static_assert(offsetof(UltCombMob, m_actionId1288) == 0x1288, "UltCombMob::m_actionId1288");
static_assert(offsetof(UltCombMob, m_velocity1a90) == 0x1a90, "UltCombMob::m_velocity1a90");
static_assert(offsetof(UltCombMob, m_forward1cd0) == 0x1cd0, "UltCombMob::m_forward1cd0");
static_assert(offsetof(UltCombMob, m_lockOn1fd0) == 0x1fd0, "UltCombMob::m_lockOn1fd0");
static_assert(offsetof(UltCombMob, m_replayInput2774) == 0x2774, "UltCombMob::m_replayInput2774");

inline UltCombMob* View(Mob* mob) { return reinterpret_cast<UltCombMob*>(mob); }

// A remote fighter that replays the received animations.
inline bool IsMobReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && View(mob)->m_replayMode273c == 1; }

inline bool IsKnockedOut(Mob* const& mob) {
    typedef int (__fastcall *Fn)(Mob*, int);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x100 / 8])(mob, -1) != 0 ||
           View(mob)->m_health100 <= 0.0f;
}

inline Mob* GetLockTarget(Mob* mob) {
    int mode = View(mob)->m_lockOn1fd0.m_mode164;
    if (mode >= 2) {
        return nullptr;
    }
    if (mode < 0) {
        return nullptr;
    }
    return View(mob)->m_lockOn1fd0.m_target050;
}

inline const JumpParams* GetJumpParams(MobAction* action) {
    return *reinterpret_cast<const JumpParams**>(reinterpret_cast<std::uint8_t*>(action) + 0x48);
}

inline bool IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}
inline bool IsAction(MobAction* action, int bacId) { return bacId == action->m_actionIdB8; }

__forceinline float MobHeight(Mob* mob) {
    Eva::EmVector center;
    MobGetCenterPos(mob, &center);
    return center.y - MobGetGroundHeight(mob);
}

inline int Bit(std::uint32_t v, int n) { return (v & (1u << n)) ? 1 : 0; }

inline float FastFabs(float x) {
    union {
        float f;
        std::uint32_t u;
    } v;
    v.f = x;
    v.u &= 0x7fffffffu;
    return v.f;
}

inline float VecX(__m128 v) { return _mm_cvtss_f32(v); }
inline float VecZ(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2))); }
inline float VecW(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3))); }

}  // namespace

const MobShareStateUltComb::EnterFn MobShareStateUltComb::kEnter[SUB_COUNT] = {
    &MobShareStateUltComb::EnterIdle, &MobShareStateUltComb::EnterRun,  &MobShareStateUltComb::EnterRise,
    &MobShareStateUltComb::EnterFall, &MobShareStateUltComb::EnterJump, &MobShareStateUltComb::EnterNone,
};
const MobShareStateUltComb::UpdateFn MobShareStateUltComb::kUpdate[SUB_COUNT] = {
    &MobShareStateUltComb::UpdateIdle, &MobShareStateUltComb::UpdateRun,  &MobShareStateUltComb::UpdateRise,
    &MobShareStateUltComb::UpdateFall, &MobShareStateUltComb::UpdateJump, &MobShareStateUltComb::UpdateNone,
};

__forceinline void MobShareStateUltComb::ChangeSub(int sub) {
    if (m_sub38 != sub) {
        m_subEntered30 = 0;
        m_prevSub34 = m_sub38;
        m_sub38 = sub;
    }
}

__forceinline void MobShareStateUltComb::ChangeByStateInline(int stateId) {
    int sub;
    switch (stateId) {
    case MOB_STATE_FW:
        sub = SUB_IDLE;
        break;
    case MOB_STATE_RUN:
        sub = SUB_RUN;
        break;
    case MOB_STATE_JUMP:
        sub = SUB_JUMP;
        break;
    case MOB_STATE_RISE:
        sub = SUB_RISE;
        break;
    case MOB_STATE_FALL:
        sub = SUB_FALL;
        break;
    default:
        return;
    }
    ChangeSub(sub);
}

// 0x140138110
void MobShareStateUltComb::OnExit() {
    View(m_mob08)->m_flags78 &= ~0x20000u;
    View(m_mob08)->m_flags78 &= ~0x100u;
}

// 0x140138130
void MobShareStateUltComb::OnEnter() {
    MobStateShareBase::OnEnter();
    m_left28 = 0;
    m_callTime2c = 0;
    m_subEntered30 = 0;
    m_prevSub34 = SUB_NOT_STARTED;
    m_sub38 = SUB_NOT_STARTED;
    MobPlayAction(m_mob08, BAC_ULT_COMB_CALL);
    View(m_mob08)->m_flags78 |= 0x20000u;
    View(m_mob08)->m_flags78 |= 0x100u;
    MobSetPitch(m_mob08, 0.0f, 0);
    m_callTime2c = 60 << 16;
    View(m_mob08)->m_lockOn1fd0.SetTarget(nullptr, m_mob08);
    MobUpdateLockOn(m_mob08);
}

// 0x1401381e0
void MobShareStateUltComb::OnPostUpdate(float dt) {
    if (View(m_mob08)->m_actionId1288 != BAC_ULT_COMB_START && m_sub38 == SUB_JUMP) {
        MoveJump(dt, m_stateTimer14, m_fromAir50, m_startY58);
    }
}

// 0x140138220
int MobShareStateUltComb::OnUpdate(float dt) {
    UltCombBattleManager* battle = g_battleManager1415681c0;
    if (View(m_mob08)->m_actionId1288 != BAC_ULT_COMB_START) {
        if (static_cast<unsigned int>(m_sub38) < SUB_COUNT) {
            EnterFn enter = kEnter[m_sub38];
            if (enter != nullptr && m_subEntered30 == 0) {
                (this->*enter)();
                m_subEntered30 = 1;
            }
            UpdateFn update = kUpdate[m_sub38];
            if (update != nullptr) {
                (this->*update)(dt);
            }
        }
    }
    if (View(m_mob08)->m_actionId1288 == BAC_ULT_COMB_CALL) {
        if (m_callTime2c <= 0) {
            MobPlayAction(m_mob08, IsAirborne());
            ChangeSub(SUB_IDLE);
        } else {
            m_callTime2c -= static_cast<int>(static_cast<std::int64_t>(dt * 3932160.0f));
        }
    }
    if (m_sub38 >= 0) {
        m_mob08->vf78(5, 0);
    }
    if (m_left28 == 0 && IsKnockedOut(m_mob08) && battle->m_ultComb4c80.IsActive() != 0) {
        battle->m_ultComb4c80.Leave(View(m_mob08)->m_index44);
        m_left28 = 1;
    }
    return 0;
}

// 0x140138380: the run's action. Returns 1 when a local fighter changed action.
int MobShareStateUltComb::SelectMoveBac(int entering) {
    if (IsMobReplayed(m_mob08)) {
        return 0;
    }
    if (entering == 0 && m_stateTimer14 < 0.133333340f) {
        return 0;
    }
    int bacId;
    if (View(m_mob08)->m_flags78 & 0x1000u) {
        MobSetGrounded(m_mob08);
        bacId = 2;
        goto selected;
    }
    if (m_rising44 != 0 || m_falling48 != 0) {
        MobSetAirborne(m_mob08);
    } else if ((View(m_mob08)->m_flags1cf4 & 4u) != 0) {
        MobSetAirborne(m_mob08);
        bacId = 0xc1;
        goto selected;
    } else if ((MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
        MobSetAirborne(m_mob08);
    } else if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
        MobSetGrounded(m_mob08);
    } else if ((View(m_mob08)->m_flags54 & 0x30u) == 0 && MobCheckHeight(m_mob08, 0.7f) != 0) {
        MobSetAirborne(m_mob08);
    }
    bacId = GetIdleBacId();
selected:
    if (bacId != GetMobAction()->m_actionIdB8) {
        m_stateTimer14 = 0.0f;
        if (IsMobLocal(m_mob08) != 0) {
            MobPlayAction(m_mob08, bacId);
            Eva::EmVector tmp;
            Eva::EmVector dir = *MobGetMoveInputDir(&tmp, m_mob08);
            MobSetFaceDir(m_mob08, &dir, 0);
            int step = View(m_mob08)->m_frameStep84;
            GetMobAction()->PreviewMovementAtOffset(step);
            return 1;
        }
    }
    return 0;
}

// 0x1401384f0: goes to the sub-state that stands for a MobStateId.
void MobShareStateUltComb::ChangeByState(int stateId) { ChangeByStateInline(stateId); }

// 0x140138540
void MobShareStateUltComb::Reset() {
    m_prevSub34 = SUB_NOT_STARTED;
    m_sub38 = SUB_NOT_STARTED;
    m_left28 = 0;
    m_subEntered30 = 0;
    m_rising44 = 0;
    m_falling48 = 0;
    m_held4c = 0;
    m_fromAir50 = 0;
    m_direction54 = 0;
    m_startY58 = 0.0f;
    m_heldTime5c = 0.0f;
    m_unk60 = 0;
    m_landingBac40 = -1;
}

// 0x140138570
void MobShareStateUltComb::EnterFall() {
    MobStateShareBase::OnEnter();
    if (!IsMobReplayed(m_mob08)) {
        MobSetPitch(m_mob08, 0.0f, 0);
        MobPlayAction(m_mob08, 0x17);
    }
}

// 0x1401385d0
void MobShareStateUltComb::EnterIdle() {
    MobStateShareBase::OnEnter();
    m_unk3c = 0;
    m_landingBac40 = -1;
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    if (View(m_mob08)->m_flags78 & 0x1000u) {
        MobPlayAction(m_mob08, 0);
        return;
    }
    int bacId = IsAirborne();
    if ((View(m_mob08)->m_flags54 & 0x30u) != 0) {
        if (MobCheckHeight(m_mob08, g_idleLandHeight1415807cc) == 0) {
            MobSetGrounded(m_mob08);
            if (FastFabs(WrapAngleRad(View(m_mob08)->m_pitch1cb8)) > g_idleLandPitch141487e78) {
                bacId = 0x1c;
                m_landingBac40 = 0x1c;
            } else {
                bacId = 0;
            }
        }
    } else if (MobCheckHeight(m_mob08, 0.5f) != 0) {
        MobSetAirborne(m_mob08);
        bacId = 1;
    }
    if (bacId != 1 && (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
        MobSetAirborne(m_mob08);
        bacId = 1;
    }
    if (bacId == 1) {
        float tilt = WrapAngleRad(View(m_mob08)->m_tilt1cbc);
        bacId = 1;
        if (tilt > g_idleTiltMax141487e7c) {
            if (GetMobAction()->HasActionEntry(0xbe) != 0) {
                bacId = 0xbe;
            }
        } else if (tilt < g_idleTiltMin141487e80) {
            if (GetMobAction()->HasActionEntry(0xbf) != 0) {
                bacId = 0xbf;
            }
        }
    }
    MobPlayAction(m_mob08, bacId);
}

// 0x140138750
void MobShareStateUltComb::EnterJump() {
    MobStateShareBase::OnEnter();
    if ((View(m_mob08)->m_flags54 & 0x30u) != 0 && MobCheckTransformReset(m_mob08, -1.0f) == 0) {
        m_fromAir50 = 1;
    } else {
        m_fromAir50 = 0;
    }

    int bacId = 0x18;
    if (IsMobReplayed(m_mob08)) {
        switch (View(m_mob08)->m_replayBac275c) {
        case 0x1d:
        case 0x1e:
        case 0x1f:
        case 0x21:
            bacId = 0x1d;
            break;
        case 0x22:
        case 0x23:
        case 0x24:
        case 0x26:
            bacId = 0x22;
            break;
        }
    } else if (IsStickTilted(g_stickJumpTilt140f6e4fc) != 0) {
        bacId = 0x1d;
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
                bacId = 0x22;
            }
        }
    }

    m_direction54 = 0;
    switch (bacId) {
    case 0x1d:
        m_direction54 = 1;
        break;
    case 0x22:
        m_direction54 = 2;
        break;
    }
    if (GetMobAction()->HasActionEntry(bacId) == 0) {
        MobSetAirborne(m_mob08);
        switch (m_direction54) {
        case 1:
            bacId = 0x1e;
            break;
        case 2:
            bacId = 0x23;
            break;
        default:
            bacId = 0x19;
            break;
        }
    }
    MobPlayAction(m_mob08, bacId);

    if (m_direction54 == 1) {
        if (IsMobLocal(m_mob08) != 0) {
            Eva::EmVector tmp;
            Eva::EmVector dir = *MobGetJumpDir(&tmp, m_mob08, g_jumpMaxTurn141487e84);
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
    } else if (m_direction54 == 2) {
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

    m_held4c = 1;
    {
        Eva::EmVector center;
        m_startY58 = MobGetCenterPos(m_mob08, &center)->y;
    }
    m_heldTime5c = 0.0f;
    MobSetPitch(m_mob08, 0.0f, 0);
}

// 0x140138c90
void MobShareStateUltComb::EnterRise() {
    MobStateShareBase::OnEnter();
    if (!IsMobReplayed(m_mob08)) {
        MobSetAirborne(m_mob08);
        MobPlayAction(m_mob08, 0x15);
    }
}

__forceinline void MobShareStateUltComb::StartMotionBlend() {
    UltCombBody* body = View(m_mob08)->m_body4d8;
    if (body != nullptr) {
        UltCombMotion* motion = body->GetMotion340(-1);
        if (motion != nullptr) {
            float blend = 0.0f;
            float rate = 0.05f;
            ComputeMotionBlendParams(&blend, &rate);
            motion->m_blend7c = blend;
            motion->m_blendRate44 = rate;
        }
    }
}

// 0x140138ce0
void MobShareStateUltComb::EnterRun() {
    MobStateShareBase::OnEnter();
    m_rising44 = m_prevSub34 == SUB_RISE ? 1 : 0;
    m_falling48 = m_prevSub34 == SUB_FALL ? 1 : 0;
    UpdateVerticalInput();
    SelectMoveBac(1);
    if (m_rising44 != 0 || m_falling48 != 0) {
        StartMotionBlend();
    }
    UpdateVerticalMove();
    UpdateFacing();
    View(m_mob08)->m_flags54 &= ~0x200u;
}

// 0x140138dc0
void MobShareStateUltComb::UpdateFacing() {
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    if (m_rising44 == 0 && m_falling48 == 0) {
        MobSetPitch(m_mob08, 0.0f, 0);
    } else {
        FaceTarget(0, 0);
    }
}

// 0x140138e30
void MobShareStateUltComb::UpdateVerticalInput() {
    if (IsMobLocal(m_mob08) != 0) {
        if (View(m_mob08)->m_command4e8->vf15() == 0) {
            m_rising44 = 0;
        }
        if (View(m_mob08)->m_command4e8->vf15() == 0 && View(m_mob08)->m_command4e8->vf17() == 0) {
            m_falling48 = 0;
        }
    } else if (IsMobReplayed(m_mob08)) {
        std::uint32_t input = View(m_mob08)->m_replayInput2774;
        m_rising44 = 0;
        m_falling48 = 0;
        if (Bit(input, 8)) {
            m_rising44 = 1;
        } else if (Bit(input, 9)) {
            m_falling48 = 1;
        } else {
            m_falling48 = 0;
        }
    }
    if (!IsMobReplayed(m_mob08) && m_falling48 != 0 && MobCheckTransformReset(m_mob08, -1.0f) != 0) {
        m_falling48 = 0;
    }
}

// 0x140138f30
void MobShareStateUltComb::UpdateVerticalMove() {
    if (m_rising44 == 0 && m_falling48 == 0) {
        View(m_mob08)->m_flags54 &= ~0x1000u;
        View(m_mob08)->m_velocity1a90 = Eva::EmMathConst::vZero;
    } else {
        View(m_mob08)->m_flags54 |= 0x1000u;
        View(m_mob08)->m_velocity1a90 =
            m_rising44 != 0 ? Eva::EmVector(0.0f, 0.125f, 0.0f, 0.0f) : Eva::EmVector(-0.0f, -0.125f, -0.0f, -0.0f);
    }
    View(m_mob08)->m_accel1aa0 = Eva::EmMathConst::vZero;
}

// 0x140138fc0
void MobShareStateUltComb::UpdateFall(float dt) {
    (void)dt;
    if (IsAction(GetMobAction(), 0x1c)) {
        if (IsActionFinished(GetMobAction(), 0x1c)) {
            ChangeByStateInline(CheckMovementOrIdle(0, 0));
        }
        return;
    }
    if (!IsMobReplayed(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            ChangeByState(next);
            return;
        }
    }
    if (IsMobLocal(m_mob08) != 0) {
        if (View(m_mob08)->m_command4e8->vf15() == 0 && View(m_mob08)->m_command4e8->vf17() == 0) {
            ChangeByState(CheckMovementOrIdle(0, 0));
            return;
        }
        if (IsStickTiltedRun() != 0) {
            ChangeSub(SUB_RUN);
            return;
        }
    }
    if (!IsMobReplayed(m_mob08) && IsActionFinished(GetMobAction(), 0x1c)) {
        ChangeByState(CheckMovementOrIdle(0, 0));
        return;
    }
    if (!IsMobReplayed(m_mob08) && !IsAction(GetMobAction(), 0x1c) && MobCheckGroundContact(m_mob08, 0) != 0) {
        MobSetGrounded(m_mob08);
        MobPlayAction(m_mob08, 0x1c);
    }
}

// 0x1401391c0
void MobShareStateUltComb::UpdateIdle(float dt) {
    (void)dt;
    int next = CheckMovementTransition(0, 0, 0);
    if (next != 0) {
        ChangeByStateInline(next);
    }
}

__forceinline void MobShareStateUltComb::Land(int bacId) {
    if (m_fromAir50 == 0) {
        MobSetGrounded(m_mob08);
    } else if (MobCheckGroundContact(m_mob08, 0) != 0) {
        MobSetGrounded(m_mob08);
        m_fromAir50 = 0;
        bacId = MobStateFilterBac(this, bacId);
    }
    MobPlayAction(m_mob08, bacId);
}

// 0x140139230
void MobShareStateUltComb::UpdateJump(float dt) {
    int table = GetActionGroupOffset();
    if (View(m_mob08)->m_command4e8->vf15() == 0) {
        m_held4c = 0;
    }
    if (m_held4c != 0) {
        m_heldTime5c = dt + m_heldTime5c;
    } else {
        m_heldTime5c = 0.0f;
    }
    if (!IsMobReplayed(m_mob08) && IsJumpMoving() != 0) {
        m_stateTimer14 += dt;
    }

    int next = CheckCancelTransition();
    if (next != 0 && next != MOB_STATE_BOOST_DASH) {
        ChangeByStateInline(next);
        return;
    }
    if (CanEnterFall() != 0) {
        ChangeSub(SUB_FALL);
        return;
    }
    if ((View(m_mob08)->m_flags78 & 0x1000u) == 0) {
        if (IsActionFinished(GetMobAction(), table + 0x18) && m_held4c != 0) {
            ChangeSub(SUB_RISE);
            return;
        }
        if (m_heldTime5c > 0.2f) {
            ChangeSub(SUB_RISE);
            return;
        }
    }

    if (IsActionFinished(GetMobAction(), table + 0x1c)) {
        ChangeByState(CheckMovementOrIdle(0, 0));
        return;
    }
    if (IsActionFinished(GetMobAction(), table + 0x18)) {
        MobSetAirborne(m_mob08);
        MobPlayAction(m_mob08, table + 0x19);
        return;
    }
    if (IsActionFinished(GetMobAction(), table + 0x1b)) {
        Land(table + 0x1c);
        return;
    }

    if (IsAction(GetMobAction(), table + 0x1a) && GetMobAction()->HasActionEntry(table + 0x1b) != 0) {
        Mob* mob = m_mob08;
        float height = m_fromAir50 != 0
                           ? MobGetCenterPos(mob, &Eva::EmVector())->y - m_startY58 - GetJumpVelocity(m_stateTimer14).y
                           : MobHeight(mob) - GetJumpVelocity(m_stateTimer14).y;
        if (height < 2.5f && GetJumpVelocity(m_stateTimer14).y <= 0.0f) {
            MobPlayAction(m_mob08, table + 0x1b);
            return;
        }
    }

    if (IsAction(GetMobAction(), table + 0x1a)) {
        if (CheckJumpLanding(m_fromAir50, m_startY58) != 0) {
            Land(table + 0x1c);
        }
    } else if (IsActionFinished(GetMobAction(), table + 0x19)) {
        MobPlayAction(m_mob08, table + 0x1a);
    }
}

// 0x140139620
void MobShareStateUltComb::UpdateRise(float dt) {
    (void)dt;
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        ChangeByStateInline(next);
        return;
    }
    if (IsMobLocal(m_mob08) == 0) {
        return;
    }
    // Around a metre above the ground the rise goes on without the button.
    float height = MobHeight(m_mob08);
    if (!(height >= g_riseHoldHeight140f6e508 - 0.25f && height < g_riseHoldHeight140f6e508 + 0.25f) &&
        View(m_mob08)->m_command4e8->vf15() == 0) {
        ChangeByState(CheckMovementOrIdle(0, 0));
        return;
    }
    if (IsStickTiltedRun() != 0) {
        ChangeSub(SUB_RUN);
    }
}

// 0x140139770
void MobShareStateUltComb::UpdateRun(float dt) {
    Command* command = View(m_mob08)->m_command4e8;
    float tilt = command->GetStickTilt();
    if (IsMobRemote(m_mob08) != 0) {
        tilt = 1.0f;
    }
    m_stateTimer14 += dt;
    UpdateVerticalInput();
    UpdateFacing();

    int next = CheckMovementTransition(0, 0, 0);
    if (next != 0) {
        if (next == MOB_STATE_FALL) {
            m_falling48 = tilt > 0.0f ? 1 : 0;
        } else if (next != MOB_STATE_RUN && next != MOB_STATE_BOOST_DASH) {
            ChangeByState(next);
            return;
        }
    } else if (IsMobLocal(m_mob08) != 0 && IsStickTilted(g_stickKeepRunTilt140f6e4f4) == 0) {
        if (m_rising44 != 0) {
            ChangeSub(SUB_RISE);
        } else if (m_falling48 != 0) {
            ChangeSub(SUB_FALL);
        } else {
            ChangeSub(SUB_IDLE);
        }
        return;
    }

    UltCombBody* body = View(m_mob08)->m_body4d8;
    if (body != nullptr) {
        body->SetStickTilt298(tilt);
    }
    if (SelectMoveBac(0) != 0) {
        StartMotionBlend();
        UpdateFacing();
    }
    View(m_mob08)->m_flags54 &= ~0x200u;
    UpdateVerticalMove();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
