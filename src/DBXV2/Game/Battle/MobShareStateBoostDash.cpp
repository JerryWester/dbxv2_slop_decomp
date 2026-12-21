#include "Game/Battle/MobShareStateBoostDash.h"
#include <cmath>
#include <cstring>
#include "Eva/EmCamera.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateTuning.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Sound/Handle.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {
int sub_1403613f0(void* handle, int cue, int a3, int a4, int a5, int a6);  // start a cue
void* sub_140362760(int player, int a2);                                   // get a handle
void sub_140363bf0(void* handle);                                          // release a handle
}  // namespace Menu

namespace Battle {

namespace {

static const float kFixedFramesPerSec = 3932160.0f;  // 60.0f * 65536.0f

struct BoostDashPadButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsActive();  // slot 5 (+0x28)
};

struct BoostDashPadDevice {
    uint8_t m_pad00[0x18];
    BoostDashPadButton* m_btn18;  // +0x18
    uint8_t m_pad20[0x88];
    BoostDashPadButton* m_btnA8;  // +0xa8
};

struct BoostDashCommandSubDA8 {
    uint8_t m_pad00[0x4c];
    int m_mode4c;  // +0x4c (0x0a skips aura stop)
};

struct BoostDashAuraObj {
    uint8_t m_pad00[0x08];
    int m_active08;  // +0x08
};

struct BoostDashSoundOwner {
    uint8_t m_pad00[8];
    int m_player08;  // +0x08
};

extern "C" {
extern const uint16_t g_boostDashStepBacTable140f6c660[6];  // 0x140f6c660: {0x89a,0x89f,0x89b,0x8a0,0x89c,0x8a1}

void MobAuraStop(BoostDashAuraObj* aura);                                      // 0x1401023a0
void MobAuraStart(BoostDashAuraObj* aura);                                     // 0x1401028a0
void StopDashTrailHandle(void* handle, int fadeMs);                            // 0x140361d00
void ReleaseDashTrailHandle(void* handle);                                     // 0x140363bf0
int MobGetGuardMoveMode(Mob* mob);                                             // 0x1400c8bb0
int IsMobRemote(Mob* mob);                                                     // 0x1400d02d0
int IsMobLocal(Mob* mob);                                                      // 0x1400d0210
int MobCheckTransformReset(Mob* mob, float value);                             // 0x1400d00c0
void MobSetPitch(Mob* mob, float pitch, int flag);                             // 0x1400e7950
void MobSetGrounded(Mob* mob);                                             // 0x1400d0ed0
void MobPlayAction(Mob* mob, int bacId);                                       // 0x1400c3be0
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);            // 0x14011f340
int MobHasLockOn(void* lockComp400, Mob* target);                              // 0x14010b2a0
void* MobGetSub1FD0A(void* sub1fd0);                                           // 0x14010f260
void* MobGetSub1FD0B(void* sub1fd0);                                           // 0x14010f310
void* MobGetSub1FD0C(void* sub1fd0);                                           // 0x14010f420
Eva::EmVector* MobGetSub1FD0VecA(void* sub1fd0, Eva::EmVector* out);           // 0x14010e760
Eva::EmVector* MobGetSub1FD0VecB(void* sub1fd0, Eva::EmVector* out);           // 0x14010ec60
Eva::EmVector* MobGetSub1FD0VecC(void* sub1fd0, Eva::EmVector* out);           // 0x14010ed60
int ClassifyRelativeDir4(const Eva::EmVector* dir, const Eva::EmVector* ref);  // 0x140278bd0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);              // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                        // 0x1400da800
void MobApplyStaminaBreak(Mob* mob, float value, int flag);                    // 0x1400d8f50
int MobCheckGroundContact(Mob* mob, int arg);                                  // 0x1400c3b30
float ComputePitchAngle(float rawAngle);                                       // 0x140278b00

Eva::EmCamera* GetActiveCamera(void* manager);                                 // 0x1400b9180
Eva::EmVector* MobGetSoundPos(Mob* mob, Eva::EmVector* out);                   // 0x1400c8550
Eva::EmVector* MobGetForward(Mob* mob, Eva::EmVector* out);                    // 0x1400c8890
float MobGetGroundHeight(Mob* mob);                                            // 0x1400c8b40
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);                  // 0x1400c96a0
void MobSetAnimSpeed(Mob* mob, float speed);                                   // 0x1400d70a0

extern BoostDashSoundOwner* g_14157fa70;       // 0x14157fa70
extern void* g_runCameraManager14157f168;      // 0x14157f168
extern float g_boostDashMaxPitch141487d08;     // 0x141487d08
extern float g_boostDashHomingCone14157fdd4;   // 0x14157fdd4 (radians)
extern const float g_guardDashHomingRange140f6e50c;  // 0x140f6e50c (5.0)
}

inline uint8_t MobFlags58Byte(const Mob* mob) {
    return *reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x58);
}
inline Command* MobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}
inline BoostDashAuraObj* MobAuraA00(Mob* mob) {
    return *reinterpret_cast<BoostDashAuraObj**>(reinterpret_cast<uint8_t*>(mob) + 0xa00);
}
inline int MobAnimTimeScale12C8(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x12c8);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline float MobRawPitch1CBC(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1cbc);
}
inline float& MobTurnRate1CE0(Mob* mob) {
    return *reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(mob) + 0x1ce0);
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
inline uint32_t& MobFlags27C0(Mob* mob) {
    return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(mob) + 0x27c0);
}
inline BoostDashPadDevice* GetCommandPad(Command* cmd) {
    return *reinterpret_cast<BoostDashPadDevice**>(reinterpret_cast<uint8_t*>(cmd) + 0xd48);
}
inline BoostDashCommandSubDA8* GetCommandSubDA8(Command* cmd) {
    return *reinterpret_cast<BoostDashCommandSubDA8**>(reinterpret_cast<uint8_t*>(cmd) + 0xda8);
}

inline int MobVCallIsStaminaEmpty(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*, int);
    void** vtbl = *reinterpret_cast<void***>(mob);
    return reinterpret_cast<Fn>(vtbl[0x100 / 8])(mob, -1);
}

// The slot of Mob that drains stamina.
struct MobDrainView {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40();
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51();
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();
    virtual void vf66();
    virtual void vf67();
    virtual void vf68();
    virtual void vf69();
    virtual void vf70();
    virtual void vf71();
    virtual void vf72();
    virtual void vf73();
    virtual void vf74();
    virtual void vf75();
    virtual void vf76();
    virtual void vf77();
    virtual void vf78();
    virtual void Drain278(float amount, Mob* attacker, int a4, int a5, int a6);  // +0x278
};
inline Mob* LockTarget(Mob* mob) {
    int mode = MobLockMode(mob);
    if (mode >= 2) {
        return nullptr;
    }
    if (mode < 0) {
        return nullptr;
    }
    return MobLockTarget(mob);
}
inline void* LockOn(Mob* mob) { return reinterpret_cast<uint8_t*>(mob) + 0x1fd0; }
inline void* TargetComponent(Mob* mob) { return reinterpret_cast<uint8_t*>(mob) + 0x400; }
inline const Eva::EmVector& TargetPos440(Mob* mob) {
    return *reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<const uint8_t*>(mob) + 0x440);
}
inline const Eva::EmVector& SelfPos430(Mob* mob) {
    return *reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<const uint8_t*>(mob) + 0x430);
}
template <typename T>
inline T& MobAt(Mob* mob, int offset) { return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset); }
// Moves at a fixed velocity from here on.
inline void SetVelocity(Mob* mob, const Eva::EmVector& velocity) {
    MobAt<Eva::EmVector>(mob, 0x1a90) = velocity;
    MobAt<Eva::EmVector>(mob, 0x1aa0) = Eva::EmMathConst::vZero;
}
__forceinline float MobHeight(Mob* mob) {
    Eva::EmVector center;
    MobGetCenterPos(mob, &center);
    return center.y - MobGetGroundHeight(mob);
}
// Scales the vector to unit length in the xz plane.
inline void NormalizeXZ(Eva::EmVector& v) {
    float len = sqrtf(v.x * v.x + v.z * v.z);
    if (len != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
    }
}
inline float FastFabs(float x) {
    union {
        float f;
        uint32_t u;
    } v;
    v.f = x;
    v.u &= 0x7fffffffu;
    return v.f;
}
inline float Clamp01(float x) {
    if (x < 0.0f) {
        return 0.0f;
    }
    return x > 1.0f ? 1.0f : x;
}
inline bool IsReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && MobVal273C(mob) == 1; }
inline Eva::EmVector& AsVector(float* v) { return *reinterpret_cast<Eva::EmVector*>(v); }
inline void StepTimer(int& timer, float dt) {
    timer -= static_cast<int>(static_cast<int64_t>(dt * kFixedFramesPerSec));
}
inline bool IsDashStartBac(int bacId) {
    return bacId == 0x07 || bacId == 0x0a || bacId == 0x1c6 || bacId == 0x2c1;
}
inline int LoopFlag(int id) {
    int loop = 0;
    if (id == 0x08 || id == 0x0b || id == 0x1c7) {
        loop = 1;
    }
    return loop;
}
inline Eva::EmVector TargetOffset(Mob* mob) {
    Eva::EmVector offset;
    _mm_store_ps(&offset.x, _mm_sub_ps(TargetPos440(mob).v, SelfPos430(mob).v));
    return offset;
}
inline bool IsDashEndBac(int bacId) { return bacId == 0x09 || bacId == 0x0c || bacId == 0x1c8; }
inline bool IsDashLoopBac(int bacId) { return bacId == 0x08 || bacId == 0x0b || bacId == 0x1c7; }
// Dash steps to the front, back, left and right, normal and awoken.
inline bool IsDashStepBac(int bacId) {
    switch (bacId) {
    case 0x0e:
    case 0x10:
    case 0x12:
    case 0x14:
    case 0x2c4:
    case 0x2c7:
    case 0x2ca:
    case 0x2cd:
        return true;
    }
    return false;
}
// Actions that hold no direction: standing, turning and the dash steps.
inline bool IsUndirectedBac(int bacId) {
    switch (bacId) {
    case 0x00:
    case 0x01:
    case 0x0d:
    case 0x0e:
    case 0x0f:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x2bc:
    case 0x2c4:
    case 0x2c6:
    case 0x2c7:
    case 0x2c9:
    case 0x2ca:
    case 0x2cc:
    case 0x2cd:
        return true;
    }
    return false;
}
// Direction an action moves in: 1 back, 2 left or right, 3 the other side.
inline int DirectionOfBac(int bacId) {
    int dir = 0;
    switch (bacId) {
    case 4:
        dir = 1;
        break;
    case 5:
        dir = 3;
        break;
    case 6:
        dir = 2;
        break;
    default:
        for (int i = 2; i < 5; ++i) {
            if (bacId == g_boostDashStepBacTable140f6c660[(i - 2) * 2] ||
                bacId == g_boostDashStepBacTable140f6c660[(i - 2) * 2 + 1]) {
                switch (i) {
                case 2:
                    dir = 1;
                    break;
                case 3:
                    dir = 3;
                    break;
                case 4:
                    dir = 2;
                    break;
                }
            }
        }
        break;
    }
    return dir;
}
// Rotation by a quarter turn about the vertical axis; sine is 1 or -1. The cosine
// is the rounding rest of cosf(pi / 2).
inline void SetQuarterTurnY(Eva::EmMatrix& out, float sine) {
    const float cosine = -4.37113883e-8f;
    out.Row(0) = Eva::EmMathConst::mIdentity.Row(0);
    out.Row(1) = Eva::EmMathConst::mIdentity.Row(1);
    out.Row(2) = Eva::EmMathConst::mIdentity.Row(2);
    out.Row(3) = Eva::EmMathConst::mIdentity.Row(3);
    out.m[0][0] = cosine;
    out.m[0][2] = sine;
    out.m[2][0] = -sine;
    out.m[2][2] = cosine;
}
inline Eva::EmVector RotateDir(const Eva::EmVector& dir, const Eva::EmMatrix& rot) {
    __m128 r = _mm_mul_ps(_mm_set1_ps(dir.x), rot.r[0]);
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(dir.y), rot.r[1]));
    r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(dir.z), rot.r[2]));
    Eva::EmVector out;
    out.v = r;
    return out;
}

}  // namespace

// 0x140122d90
MobShareStateBoostDash::MobShareStateBoostDash(Mob* mob)
    : MobStateShareBase(mob, MOB_STATE_BOOST_DASH, -1) {
    m_entryBacId2c = -1;
    m_exitState28 = 0;
    _mm_storeu_ps(m_dashDir30, _mm_load_ps(&Eva::EmMathConst::vW.x));
    m_backDashTurn40 = 0;
    m_descend44 = 0;
    m_backDashTimer48 = 0;
    m_homingActive4c = 0;
    m_homingDist50 = 0;
    m_pitchScale54 = 0.0f;
    m_prevBacId58 = -1;
    m_savedAnimSpeed5c = 0;
    m_trailTimer220 = 0;
    std::memset(m_trailHandles60, 0, sizeof(m_trailHandles60));
}

__forceinline void MobShareStateBoostDash::StopEffects() {
    if (m_mob08 != nullptr) {
        Command* cmd = MobCommand(m_mob08);
        if (cmd == nullptr || GetCommandSubDA8(cmd) == nullptr ||
            GetCommandSubDA8(cmd)->m_mode4c != 0xa) {
            if (m_exitState28 != MOB_STATE_GUARD_DASH) {
                BoostDashAuraObj* aura = MobAuraA00(m_mob08);
                if (aura != nullptr) {
                    MobAuraStop(aura);
                }
            }
        }
    }

    for (int i = 0; i < 56; ++i) {
        if (m_trailHandles60[i] != nullptr) {
            StopDashTrailHandle(m_trailHandles60[i], 500);
            ReleaseDashTrailHandle(m_trailHandles60[i]);
            m_trailHandles60[i] = nullptr;
        }
    }
}

// 0x140122e10 (deleting dtor)
inline MobShareStateBoostDash::~MobShareStateBoostDash() {
    StopEffects();
}

// 0x140122f00
void MobShareStateBoostDash::OnExit() {
    StopEffects();
}

// 0x140122fa0
float MobShareStateBoostDash::GetElapsedTime() {
    if (MobGetGuardMoveMode(m_mob08) == 0xc) {
        return 0.05f;
    }
    return 0.125f;
}

// 0x140122fd0
float MobShareStateBoostDash::vf06() {
    if (MobGetGuardMoveMode(m_mob08) == 0xc) {
        return 0.0872664601f;  // 5 degrees (0x3db2b8c2)
    }
    return 0.785398185f;  // 45 degrees (0x3f490fdb)
}

// 0x140123000
void MobShareStateBoostDash::OnEnter() {
    int prevBac = GetMobAction()->m_actionIdB8;
    MobStateShareBase::OnEnter();

    m_entryBacId2c = GetMobAction()->m_actionIdB8;
    m_backDashTurn40 = 0;
    m_descend44 = 0;
    m_homingActive4c = 0;
    m_homingDist50 = 0;
    m_pitchScale54 = 0.0f;
    m_prevBacId58 = prevBac;
    m_savedAnimSpeed5c = MobAnimTimeScale12C8(m_mob08);
    m_trailTimer220 = 0;
    std::memset(m_trailHandles60, 0, sizeof(m_trailHandles60));

    if (IsReplayed(m_mob08)) {
        AsVector(m_dashDir30) = Eva::EmMathConst::vZero;
        return;
    }

    if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
        MobSetPitch(m_mob08, 0.0f, 0);
        MobSetGrounded(m_mob08);
    }

    int startBac;
    if (MobGetGuardMoveMode(m_mob08) == 0xc && CanEnterJumpBlock() == 0) {
        startBac = 0x0a;
    } else if (MobGetGuardMoveMode(m_mob08) == 0xe && (MobFlags58Byte(m_mob08) & 3u) != 0) {
        startBac = 0x1c6;
    } else {
        int cur = GetMobAction()->m_actionIdB8;
        switch (cur) {
        case 0x2bc:
        case 0x2c6:
        case 0x2c9:
        case 0x2cc:
            startBac = 0x2c1;
            break;
        default:
            startBac = 0x07;
            break;
        }
    }

    if (MobPrevStateId(m_mob08) == MOB_STATE_DOWN_RECOVERY && prevBac == 0x56) {
        startBac = GetLoopBac();
    }
    BoostDashAuraObj* aura = MobAuraA00(m_mob08);
    if (aura != nullptr && aura->m_active08 == 0) {
        startBac = GetLoopBac();
    }
    MobPlayAction(m_mob08, startBac);

    // The input direction goes through the variable that holds the target direction next.
    Eva::EmVector targetDir;
    AsVector(m_dashDir30) = *MobGetMoveInputDir(&targetDir, m_mob08);

    targetDir = Eva::EmMathConst::vW;
    int hasTarget = 0;
    if (MobHasLockOn(TargetComponent(m_mob08), LockTarget(m_mob08)) != 0) {
        hasTarget = 1;
        targetDir.v = _mm_sub_ps(TargetPos440(m_mob08).v, SelfPos430(m_mob08).v);
    }

    if (MobGetSub1FD0A(LockOn(m_mob08)) != nullptr || MobGetSub1FD0B(LockOn(m_mob08)) != nullptr ||
        MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
        Eva::EmVector tmpVec;
        if (MobGetSub1FD0A(LockOn(m_mob08)) != nullptr) {
            targetDir = *MobGetSub1FD0VecA(LockOn(m_mob08), &tmpVec);
            hasTarget = 1;
        }
        if (MobGetSub1FD0B(LockOn(m_mob08)) != nullptr) {
            targetDir = *MobGetSub1FD0VecB(LockOn(m_mob08), &tmpVec);
            hasTarget = 1;
        }
        if (MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
            targetDir = *MobGetSub1FD0VecC(LockOn(m_mob08), &tmpVec);
            hasTarget = 1;
        }
    }

    if (hasTarget != 0 && IsTargetWithinDistSq(-1.0f) != 0 &&
        ClassifyRelativeDir4(reinterpret_cast<const Eva::EmVector*>(m_dashDir30), &targetDir) == 1) {
        m_backDashTurn40 = 1;
        m_backDashTimer48 = 0x50000;
    }

    if (MobPrevStateId(m_mob08) == MOB_STATE_JUMP) {
        MobSetFaceDir(m_mob08, reinterpret_cast<const Eva::EmVector*>(m_dashDir30), 1);
    } else if (m_backDashTurn40 == 0) {
        MobSetFaceDir(m_mob08, reinterpret_cast<const Eva::EmVector*>(m_dashDir30), 0);
    }
}

// 0x140123350
int MobShareStateBoostDash::OnUpdate(float dt) {
    UpdateTrails(dt);

    if (!IsReplayed(m_mob08)) {
        int cancelState = CheckCancelTransition();
        if (cancelState != 0) {
            m_exitState28 = cancelState;
            return cancelState;
        }

        if (IsStopAction() != 0 && GetMobAction()->IsCurrentAnimFinished() != 0) {
            int next = CheckMovementOrIdle(0, 0);
            m_exitState28 = next;
            return next;
        }

        if (IsDashLoopBac(GetMobAction()->m_actionIdB8)) {
            int moveNext = CheckMovementOrIdle(0, 0);
            if (MobGetGuardMoveMode(m_mob08) == 0xb && moveNext == MOB_STATE_GUARD) {
                m_exitState28 = MOB_STATE_GUARD_DASH;
                return MOB_STATE_GUARD_DASH;
            }
        }
    }

    int isModeC = (MobGetGuardMoveMode(m_mob08) == 0xc) ? 1 : 0;

    if (!IsReplayed(m_mob08)) {
        if (IsDashStartBac(GetMobAction()->m_actionIdB8) && IsMobLocal(m_mob08) != 0 && CanEnterBoostDash() == 0 &&
            isModeC == 0) {
            {
                int startBac = GetMobAction()->m_actionIdB8;
                Eva::EmVector dir = AsVector(m_dashDir30);
                int stepBac = (startBac == 0x2c1) ? 0x2c4 : 0x0e;

                Eva::EmVector targetDir = Eva::EmMathConst::vW;
                int hasTarget = 0;
                if (MobHasLockOn(TargetComponent(m_mob08), LockTarget(m_mob08)) != 0) {
                    hasTarget = 1;
                                targetDir.v = _mm_sub_ps(TargetPos440(m_mob08).v, SelfPos430(m_mob08).v);
                }

                if (MobGetSub1FD0A(LockOn(m_mob08)) != nullptr || MobGetSub1FD0B(LockOn(m_mob08)) != nullptr ||
                    MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
                    Eva::EmVector tmpVec;
                    if (MobGetSub1FD0A(LockOn(m_mob08)) != nullptr) {
                        targetDir = *MobGetSub1FD0VecA(LockOn(m_mob08), &tmpVec);
                    }
                    if (MobGetSub1FD0B(LockOn(m_mob08)) != nullptr) {
                        targetDir = *MobGetSub1FD0VecB(LockOn(m_mob08), &tmpVec);
                    }
                    if (MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
                        targetDir = *MobGetSub1FD0VecC(LockOn(m_mob08), &tmpVec);
                    }
                    hasTarget = 1;
                }

                if (hasTarget != 0 && MobGetGuardMoveMode(m_mob08) != 0xb) {
                    int relDir;
                    if (IsTargetWithinDistSq(-1.0f) != 0 || IsUndirectedBac(m_entryBacId2c)) {
                        relDir = ClassifyRelativeDir4(&AsVector(m_dashDir30), &targetDir);
                    } else {
                        relDir = DirectionOfBac(m_entryBacId2c);
                    }

                    switch (relDir) {
                    case 1:
                        dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(-1.0f));
                        stepBac = startBac == 0x2c1 ? 0x2c7 : 0x10;
                        break;
                    case 2: {
                        Eva::EmMatrix rot;
                        SetQuarterTurnY(rot, 1.0f);
                        dir = RotateDir(dir, rot);
                        stepBac = startBac == 0x2c1 ? 0x2cd : 0x14;
                        break;
                    }
                    case 3: {
                        Eva::EmMatrix rot;
                        SetQuarterTurnY(rot, -1.0f);
                        dir = RotateDir(dir, rot);
                        stepBac = startBac == 0x2c1 ? 0x2ca : 0x12;
                        break;
                    }
                    }
                }

                MobFlags27C0(m_mob08) |= 0x80u;
                MobSetFaceDir(m_mob08, &dir, 1);
                MobSetAirborne(m_mob08);
                MobPlayAction(m_mob08, stepBac);
                m_backDashTurn40 = 0;
            }
        } else if (IsDashStartBac(GetMobAction()->m_actionIdB8)) {
            if (GetMobAction()->IsCurrentAnimFinished() != 0) {
                if (isModeC == 0) {
                    MobSetAirborne(m_mob08);
                }
                int loopBac = GetLoopBac();
                MobPlayAction(m_mob08, loopBac);
                m_backDashTurn40 = 0;
            }
        }
    }

    if (m_backDashTurn40 != 0) {
        if (m_backDashTimer48 <= 0) {
            MobSetFaceDir(m_mob08, reinterpret_cast<const Eva::EmVector*>(m_dashDir30), 1);
            m_backDashTurn40 = 0;
        }
        StepTimer(m_backDashTimer48, dt);
    }

    bool stop = false;
    if (MobVCallIsStaminaEmpty(m_mob08) != 0 && m_mob08->Func0CFFE0() == 0) {
        MobApplyStaminaBreak(m_mob08, -1.0f, 1);
        stop = true;
    } else if (m_mob08->Func0CFFE0() != 0 && IsDashLoopBac(GetMobAction()->m_actionIdB8)) {
        stop = true;
    } else {
        if (IsMobLocal(m_mob08) != 0 && IsDashLoopBac(GetMobAction()->m_actionIdB8)) {
            if (IsStickTilted(g_stickDashTilt140f6e4f0) == 0) {
                stop = true;
            } else if (isModeC != 0) {
                if (MobCheckGroundContact(m_mob08, 0) != 0) {
                    MobSetGrounded(m_mob08);
                } else {
                    MobSetAirborne(m_mob08);
                }
                int loopBac = GetLoopBac();
                if (loopBac != GetMobAction()->m_actionIdB8) {
                    BoostDashAuraObj* aura = MobAuraA00(m_mob08);
                    if (aura != nullptr) {
                        MobAuraStop(aura);
                        if (loopBac != 0x0b) {
                            MobAuraStart(aura);
                        }
                    }
                    MobPlayAction(m_mob08, loopBac);
                }
            }
        }
    }

    if (stop) {
        if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
            MobSetPitch(m_mob08, 0.0f, 0);
            MobSetGrounded(m_mob08);
        }
        int stopBac;
        if (MobGetGuardMoveMode(m_mob08) == 0xc && CanEnterJumpBlock() == 0) {
            stopBac = 0x0c;
        } else if (MobGetGuardMoveMode(m_mob08) == 0xe && (MobFlags58Byte(m_mob08) & 3u) != 0) {
            stopBac = 0x1c8;
        } else {
            stopBac = 0x09;
        }
        MobPlayAction(m_mob08, stopBac);
    }

    BoostDashAuraObj* aura = MobAuraA00(m_mob08);
    if (aura != nullptr) {
        if (IsDashLoopBac(GetMobAction()->m_actionIdB8)) {
            MobAuraStart(aura);
            reinterpret_cast<MobDrainView*>(m_mob08)->Drain278(Common::GetFrameRateRatio() * 0.16f, m_mob08, -1, -1, -1);
        } else {
            MobAuraStop(aura);
        }
    }

    UpdateSteering();
    if (m_homingActive4c != 0) {
        MobTurnRate1CE0(m_mob08) = 0.5f;
    } else {
        float rate = GetElapsedTime();
        MobTurnRate1CE0(m_mob08) = rate;
    }

    if (!IsReplayed(m_mob08)) {
        if (IsDashStepBac(GetMobAction()->m_actionIdB8) && IsTargetWithinDistSq(-1.0f) != 0) {
            FaceTarget(1, 1);
        } else {
            if (MobHasLockOn(TargetComponent(m_mob08), LockTarget(m_mob08)) != 0 ||
                MobGetSub1FD0A(LockOn(m_mob08)) != nullptr || MobGetSub1FD0B(LockOn(m_mob08)) != nullptr ||
                MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
                if (m_homingActive4c != 0) {
                    Eva::EmVector tmpVec;
                    if (MobGetSub1FD0A(LockOn(m_mob08)) != nullptr) {
                        MobGetSub1FD0VecA(LockOn(m_mob08), &tmpVec);
                    }
                    if (MobGetSub1FD0B(LockOn(m_mob08)) != nullptr) {
                        MobGetSub1FD0VecB(LockOn(m_mob08), &tmpVec);
                    }
                    if (MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
                        MobGetSub1FD0VecC(LockOn(m_mob08), &tmpVec);
                    }
                    FaceTargetPitchOnly();
                    MobSetPitch(m_mob08, ComputePitchAngle(MobRawPitch1CBC(m_mob08)) * m_pitchScale54, 0);
                } else {
                    MobSetPitch(m_mob08, 0.0f, 0);
                }
            } else if (IsMobLocal(m_mob08) != 0) {
                MobSetPitch(m_mob08, 0.0f, 0);
            }
        }

        bool skipMove = false;
        if (IsStopAction() != 0) {
            BoostDashPadDevice* pad = GetCommandPad(MobCommand(m_mob08));
            if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
                skipMove = true;
            }
        }
        if (!skipMove) {
            UpdatePitchInput();
        }
    }

    return 0;
}

// 0x140123e50: loop action for the current way of moving.
int MobShareStateBoostDash::GetLoopBac() {
    if (MobGetGuardMoveMode(m_mob08) == 0x0c && CanEnterJumpBlock() == 0) {
        return 0x0b;
    }
    if (MobGetGuardMoveMode(m_mob08) == 0x0e && (MobFlags58Byte(m_mob08) & 3) != 0) {
        return 0x1c7;
    }
    return 0x08;
}

// 0x140123eb0: a dash step or the end of the dash plays.
int MobShareStateBoostDash::IsStopAction() {
    if (IsDashStepBac(GetMobAction()->m_actionIdB8)) {
        return 1;
    }
    if (IsDashEndBac(GetMobAction()->m_actionIdB8)) {
        return 1;
    }
    return 0;
}

// 0x140123f30: homing on the target while it is inside the cone.
void MobShareStateBoostDash::UpdateSteering() {
    uint8_t isLoop = 0;
    m_homingActive4c = 0;
    if (IsReplayed(m_mob08)) {
        return;
    }
    if (MobGetGuardMoveMode(m_mob08) == 0x0c) {
        return;
    }
    if (MobHasLockOn(TargetComponent(m_mob08), LockTarget(m_mob08)) == 0 &&
        MobGetSub1FD0A(LockOn(m_mob08)) == nullptr && MobGetSub1FD0B(LockOn(m_mob08)) == nullptr &&
        MobGetSub1FD0C(LockOn(m_mob08)) == nullptr) {
        MobSetAnimSpeed(m_mob08, 1.0f);
        return;
    }

    Eva::EmVector toTarget;
    toTarget = TargetOffset(m_mob08);
    if (MobGetSub1FD0A(LockOn(m_mob08)) != nullptr) {
        toTarget = *MobGetSub1FD0VecA(LockOn(m_mob08), &toTarget);
    }
    if (MobGetSub1FD0B(LockOn(m_mob08)) != nullptr) {
        toTarget = *MobGetSub1FD0VecB(LockOn(m_mob08), &toTarget);
    }
    if (MobGetSub1FD0C(LockOn(m_mob08)) != nullptr) {
        toTarget = *MobGetSub1FD0VecC(LockOn(m_mob08), &toTarget);
    }
    Eva::EmVector forward;
    MobGetForward(m_mob08, &forward);

    forward.y = 0.0f;
    Eva::EmVector flatTarget;
    flatTarget.x = toTarget.x;
    flatTarget.y = 0.0f;
    flatTarget.z = toTarget.z;
    flatTarget.w = toTarget.w;
    NormalizeXZ(flatTarget);
    NormalizeXZ(forward);
    float dot = forward.x * flatTarget.x + forward.y * flatTarget.y + forward.z * flatTarget.z;
    float cone = cosf(g_boostDashHomingCone14157fdd4);
    if (dot >= cone) {
        m_homingActive4c = 1;
        float dist = sqrtf(toTarget.y * toTarget.y + toTarget.x * toTarget.x + toTarget.z * toTarget.z);
        m_homingDist50 = dist;
        float ratio = dist / g_guardDashHomingRange140f6e50c;
        float near = ratio < 0.1f ? 0.1f : (ratio < 1.0f ? ratio : 1.0f);
        float scale = (dot - cone) / (1.0f - cone);
        scale *= scale;
        m_pitchScale54 = scale;
        float speed = scale * near + 1.0f;
        isLoop = LoopFlag(GetMobAction()->m_actionIdB8);
        if (isLoop == 0) {
            speed = 1.0f;
        }
        MobSetAnimSpeed(m_mob08, speed);
    } else {
        MobSetAnimSpeed(m_mob08, 1.0f);
    }
}

// 0x1401242e0: rising and falling with the ascend and descend buttons.
void MobShareStateBoostDash::UpdatePitchInput() {
    if (IsReplayed(m_mob08)) {
        return;
    }
    if (MobAt<uint32_t>(m_mob08, 0x78) & 0x1000u) {
        return;
    }
    int ascend = 0;
    if (IsMobLocal(m_mob08) != 0) {
        if (MobCommand(m_mob08)->vf16() != 0) {
            m_descend44 = 1;
        }
        if (m_descend44 != 0 && MobCommand(m_mob08)->vf15() == 0 && MobCommand(m_mob08)->vf17() == 0) {
            m_descend44 = 0;
        }
        if (CanEnterJumpHeld() != 0) {
            ascend = 1;
        }
        if (m_descend44 != 0) {
            MobAt<uint32_t>(m_mob08, 0x70) |= 0x200u;
        } else if (ascend != 0) {
            MobAt<uint32_t>(m_mob08, 0x70) |= 0x400u;
        }
    } else {
        uint32_t input = MobAt<uint32_t>(m_mob08, 0x2774);
        if (input & 0x100u) {
            ascend = 1;
        } else if (input & 0x200u) {
            m_descend44 = 1;
        }
    }
    if (MobGetGuardMoveMode(m_mob08) == 0x0c) {
        Eva::EmVector move;
        const Eva::EmVector* velocity;
        if (m_descend44 == 0 && ascend == 0) {
            MobAt<uint32_t>(m_mob08, 0x54) &= ~0x1000u;
            velocity = &Eva::EmMathConst::vZero;
        } else {
            MobAt<uint32_t>(m_mob08, 0x54) |= 0x1000u;
            velocity = &move;
            if (ascend != 0) {
                move.v = _mm_setr_ps(0.0f, 0.25f, 0.0f, 0.0f);
            } else {
                move.v = _mm_setr_ps(-0.0f, -0.25f, -0.0f, -0.0f);
            }
        }
        MobAt<Eva::EmVector>(m_mob08, 0x1a90) = *velocity;
        MobAt<Eva::EmVector>(m_mob08, 0x1aa0) = Eva::EmMathConst::vZero;
        return;
    }
    if (m_descend44 != 0) {
        float pitch = ComputePitchAngle(MobAt<float>(m_mob08, 0x1cb8));
        float ratio = Clamp01(FastFabs(pitch) / g_boostDashMaxPitch141487d08);
        pitch += ratio * 0.4f - 0.4f;
        float height = MobHeight(m_mob08);
        if (pitch < 0.0f && height < 3.0f) {
            if (height < 0.25f) {
                pitch = 0.0f;
            } else {
                pitch *= (height - 0.25f) * (1.0f / 2.75f);
            }
        }
        float lowest = -g_boostDashMaxPitch141487d08;
        MobSetPitch(m_mob08, lowest > pitch ? lowest : pitch, 0);
    } else if (CanEnterJumpHeld() != 0) {
        float pitch = ComputePitchAngle(MobAt<float>(m_mob08, 0x1cb8));
        float ratio = Clamp01(FastFabs(pitch) / g_boostDashMaxPitch141487d08);
        pitch += (1.0f - ratio) * 0.4f;
        MobSetPitch(m_mob08, pitch < g_boostDashMaxPitch141487d08 ? pitch : g_boostDashMaxPitch141487d08, 0);
    }
}

// 0x1401245e0: starts a trail sound at high speed and moves the running ones along.
void MobShareStateBoostDash::UpdateTrails(float dt) {
    int bacId = MobAt<int>(m_mob08, 0x1288);
    if (MobAt<float>(m_mob08, 0x12c8) >= 1.5f) {
        if (m_trailTimer220 <= 0) {
            m_trailTimer220 = 0x140000;
            int slot = -1;
            for (unsigned int i = 0; i < 56; ++i) {
                if (m_trailHandles60[i] == nullptr) {
                    slot = static_cast<int>(i);
                    break;
                }
            }
            if (slot >= 0) {
                m_trailHandles60[slot] = Menu::sub_140362760(g_14157fa70->m_player08, 0);
                if (m_trailHandles60[slot] != nullptr) {
                    Menu::sub_1403613f0(m_trailHandles60[slot], 0x5f, 0, 0, 0, 0);
                }
            }
        }
    } else {
        StepTimer(m_trailTimer220, dt);
        if (m_trailTimer220 < 0) {
            m_trailTimer220 = 0;
        }
    }

    for (int i = 0; i < 56; ++i) {
        Sound::Handle* trail = static_cast<Sound::Handle*>(m_trailHandles60[i]);
        if (trail == nullptr) {
            continue;
        }
        if (trail->IsStopped() != 0) {
            Menu::sub_140363bf0(m_trailHandles60[i]);
            m_trailHandles60[i] = nullptr;
            continue;
        }
        Eva::EmVector pos;
        MobGetSoundPos(m_mob08, &pos);
        Eva::EmVector forward = MobAt<Eva::EmVector>(m_mob08, 0x1cd0);
        Eva::EmCamera* camera = GetActiveCamera(g_runCameraManager14157f168);
        Eva::EmVector cameraPos;
        Eva::EmVector cameraDir;
        if (camera != nullptr) {
            cameraPos = camera->GetPosition();
            cameraDir.v = _mm_sub_ps(camera->GetInterest().v, cameraPos.v);
        }
        static_cast<Sound::Handle*>(m_trailHandles60[i])->SetSourceTransform(&pos, &forward);
        static_cast<Sound::Handle*>(m_trailHandles60[i])->SetListenerTransform(&cameraPos, &cameraDir);
        static_cast<Sound::Handle*>(m_trailHandles60[i])->UpdateDistanceControl(&pos, &cameraPos, g_moveSoundRange140f6e4b8);
    }
    m_prevBacId58 = bacId;
    m_savedAnimSpeed5c = MobAnimTimeScale12C8(m_mob08);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
