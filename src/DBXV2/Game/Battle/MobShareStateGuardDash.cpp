#include "Game/Battle/MobShareStateGuardDash.h"
#include <cstring>
#include <cmath>
#include "Eva/EmCamera.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateTuning.h"
#include "Game/Sound/Handle.h"

namespace XG {
namespace Game {
namespace Menu {
int sub_1403613f0(void* handle, int cue, int a3, int a4, int a5, int a6);  // start a cue
void sub_140361d00(void* handle, int fade_ms);                             // fade out
void* sub_140362760(int player, int a2);                                   // get a handle
void sub_140363bf0(void* handle);                                          // release a handle
}  // namespace Menu

namespace Battle {

namespace {

// One button of the pad layout at Command+0xd48.
struct RunPadButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsActive();  // +0x28
};

struct RunPad {
    std::uint8_t m_pad00[0x18];
    RunPadButton* m_button18;  // +0x18
    std::uint8_t m_pad20[0x88];
    RunPadButton* m_buttonA8;  // +0xa8
};

// Running motion of the body model.
struct RunMotion {
    std::uint8_t m_pad00[0x40];
    float m_unk40;         // +0x40
    float m_blendRate44;   // +0x44
    std::uint8_t m_pad48[0x30];
    float m_unk78;         // +0x78
    float m_blend7c;       // +0x7c
};

struct RunBody {
    void SetMotionParam10(float v) {
        typedef void (__fastcall *Fn)(RunBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x10 / 8])(this, v);
    }
    void SetStickTilt298(float v) {
        typedef void (__fastcall *Fn)(RunBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x298 / 8])(this, v);
    }
    RunMotion* GetMotion340(int layer) {
        typedef RunMotion* (__fastcall *Fn)(RunBody*, int);
        return reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x340 / 8])(this, layer);
    }
};

struct GuardDashAura;

struct RunSubState {
    std::uint8_t m_pad00[0x78];
    int m_kind78;  // +0x78
};

struct RunSoundOwner {
    std::uint8_t m_pad00[8];
    int m_player08;  // +0x08
};

// Lock-on component at Mob+0x1fd0.
struct RunLockOn {
    std::uint8_t m_pad00[0x50];
    Mob* m_target50;  // +0x50
    std::uint8_t m_pad58[0x10c];
    int m_mode164;    // +0x164

    Mob* GetTarget() { return static_cast<unsigned int>(m_mode164) <= 1u ? m_target50 : nullptr; }
};

extern "C" {
extern float g_guardDashMaxPitch141487d9c;  // 0x141487d9c
extern float g_guardDashHomingCone14158011c;  // 0x14158011c (radians)
extern const float g_guardDashHomingRange140f6e50c;  // 0x140f6e50c (5.0)
extern RunSoundOwner* g_14157fa70;         // 0x14157fa70
extern void* g_runCameraManager14157f168;  // 0x14157f168

Eva::EmCamera* GetActiveCamera(void* manager);                                 // 0x1400b9180
void ComputeMotionBlendParams(float* outBlend, float* rate);                   // 0x1400bdc80
int MobCheckGroundContact(Mob* mob, int arg);                                  // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                                       // 0x1400c3be0
Eva::EmVector* MobGetSoundPos(Mob* mob, Eva::EmVector* out);                   // 0x1400c8550
std::uint64_t MobGetStatusFlags(Mob* mob);                                     // 0x1400c8b00
float MobGetGroundHeight(Mob* mob);                                            // 0x1400c8b40
int MobGetGuardMoveMode(Mob* mob);                                             // 0x1400c8bb0
RunPad* MobGetPad(Mob* mob);                                                   // 0x1400c8bc0
Eva::EmVector* MobGetFrameMove(Mob* mob, Eva::EmVector* out);                  // 0x1400c9290
int MobGetControlKind(Mob* mob);                                               // 0x1400c9340
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);                  // 0x1400c96a0
int MobCheckTransformReset(Mob* mob, float value);                             // 0x1400d00c0
int IsMobLocal(Mob* mob);                                                      // 0x1400d0210
int IsMobRemote(Mob* mob);                                                     // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                                 // 0x1400d0ed0
Eva::EmVector* MobMoveToVelocity(Mob* mob, Eva::EmVector* out, const Eva::EmVector* move);  // 0x1400d25b0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);              // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                                 // 0x1400da800
void MobSetPitch(Mob* mob, float pitch, int flag);                             // 0x1400e7950
Eva::EmVector* MobGetSub1FD0VecA(void* sub1fd0, Eva::EmVector* out);           // 0x14010e760
Eva::EmVector* MobGetSub1FD0VecB(void* sub1fd0, Eva::EmVector* out);           // 0x14010ec60
Eva::EmVector* MobGetSub1FD0VecC(void* sub1fd0, Eva::EmVector* out);           // 0x14010ed60
void* MobGetSub1FD0A(void* sub1fd0);                                           // 0x14010f260
void* MobGetSub1FD0B(void* sub1fd0);                                           // 0x14010f310
void* MobGetSub1FD0C(void* sub1fd0);                                           // 0x14010f420
void MobSoundPlay(void* sndMgr, int ch, int seId, int mode);                   // 0x1401162c0
Eva::EmVector* MobGetForward(Mob* mob, Eva::EmVector* out);                    // 0x1400c8890
void MobSetAnimSpeed(Mob* mob, float speed);                                   // 0x1400d70a0
void MobApplyStaminaBreak(Mob* mob, float value, int flag);                    // 0x1400d8f50
int MobHasLockOn(void* lockComp400, Mob* target);                              // 0x14010b2a0
void MobAuraStop(GuardDashAura* aura);                                          // 0x1401023a0
void MobAuraStart(GuardDashAura* aura);                                         // 0x1401028a0
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);            // 0x14011f340
int MobIsLinkedMoveBac(Mob* mob, int bacId);                                   // 0x140120d30
float WrapAngleRad(float angle);                                               // 0x140278b00
int ClassifyRelativeDir4(const Eva::EmVector* dir, const Eva::EmVector* ref);  // 0x140278bd0
}

// The part of Mob this state uses.
struct RunMob {
    std::uint8_t m_pad0000[0x54];
    std::uint32_t m_flags54;         // +0x0054 0x30 = airborne, 0x200 = strafing, 0x1000 = own velocity
    std::uint8_t m_pad0058[0xc];
    std::uint32_t m_flags64;         // +0x0064
    std::uint8_t m_pad0068[8];
    std::uint32_t m_flags70;         // +0x0070 0x200 = falls, 0x400 = rises
    std::uint32_t m_pad0074;
    std::uint32_t m_flags78;         // +0x0078 0x1000 = cannot leave the ground
    std::uint8_t m_pad007c[8];
    int m_frameStep84;               // +0x0084
    std::uint8_t m_pad0088[0x3a8];
    Eva::EmVector m_selfPos430;      // +0x0430
    Eva::EmVector m_targetPos440;    // +0x0440
    std::uint8_t m_pad0450[0x88];
    RunBody* m_body4d8;              // +0x04d8
    std::uint64_t m_pad04e0;
    Command* m_command4e8;           // +0x04e8
    std::uint8_t m_pad04f0[0x4e8];
    void* m_soundMgr9d8;             // +0x09d8
    std::uint8_t m_pad09e0[0x20];
    GuardDashAura* m_auraA00;        // +0x0a00
    std::uint8_t m_pad0a08[0x798];
    RunSubState* m_subState11a0;     // +0x11a0
    std::uint8_t m_pad11a8[0x28];
    std::uint8_t m_action11d0[0xb8]; // +0x11d0 MobAction
    int m_actionId1288;              // +0x1288
    std::uint8_t m_pad128c[0x3c];
    float m_animSpeed12c8;           // +0x12c8
    std::uint8_t m_pad12cc[0x2f8];
    int m_prevState15c4;             // +0x15c4
    std::uint8_t m_pad15c8[0x2b0];
    int m_stepActive1878;            // +0x1878
    int m_stepSerial187c;            // +0x187c
    std::uint8_t m_pad1880[0x210];
    Eva::EmVector m_velocity1a90;    // +0x1a90
    Eva::EmVector m_accel1aa0;       // +0x1aa0
    std::uint8_t m_pad1ab0[0x208];
    float m_pitch1cb8;               // +0x1cb8
    float m_targetPitch1cbc;         // +0x1cbc
    std::uint8_t m_pad1cc0[0x10];
    Eva::EmVector m_forward1cd0;     // +0x1cd0
    float m_turnRate1ce0;            // +0x1ce0
    std::uint8_t m_pad1ce4[0x10];
    std::uint32_t m_flags1cf4;       // +0x1cf4
    std::uint8_t m_pad1cf8[0x2d8];
    RunLockOn m_lockOn1fd0;          // +0x1fd0
    std::uint8_t m_pad2138[0x604];
    int m_replayMode273c;            // +0x273c
    std::uint8_t m_pad2740[0x34];
    std::uint32_t m_replayInput2774; // +0x2774
};
static_assert(offsetof(RunMob, m_flags78) == 0x78, "RunMob::m_flags78");
static_assert(offsetof(RunMob, m_selfPos430) == 0x430, "RunMob::m_selfPos430");
static_assert(offsetof(RunMob, m_command4e8) == 0x4e8, "RunMob::m_command4e8");
static_assert(offsetof(RunMob, m_soundMgr9d8) == 0x9d8, "RunMob::m_soundMgr9d8");
static_assert(offsetof(RunMob, m_subState11a0) == 0x11a0, "RunMob::m_subState11a0");
static_assert(offsetof(RunMob, m_actionId1288) == 0x1288, "RunMob::m_actionId1288");
static_assert(offsetof(RunMob, m_prevState15c4) == 0x15c4, "RunMob::m_prevState15c4");
static_assert(offsetof(RunMob, m_stepActive1878) == 0x1878, "RunMob::m_stepActive1878");
static_assert(offsetof(RunMob, m_velocity1a90) == 0x1a90, "RunMob::m_velocity1a90");
static_assert(offsetof(RunMob, m_pitch1cb8) == 0x1cb8, "RunMob::m_pitch1cb8");
static_assert(offsetof(RunMob, m_auraA00) == 0xa00, "RunMob::m_auraA00");
static_assert(offsetof(RunMob, m_animSpeed12c8) == 0x12c8, "RunMob::m_animSpeed12c8");
static_assert(offsetof(RunMob, m_turnRate1ce0) == 0x1ce0, "RunMob::m_turnRate1ce0");
static_assert(offsetof(RunMob, m_flags1cf4) == 0x1cf4, "RunMob::m_flags1cf4");
static_assert(offsetof(RunMob, m_lockOn1fd0) == 0x1fd0, "RunMob::m_lockOn1fd0");
static_assert(offsetof(RunMob, m_replayMode273c) == 0x273c, "RunMob::m_replayMode273c");
static_assert(offsetof(RunMob, m_replayInput2774) == 0x2774, "RunMob::m_replayInput2774");

inline RunMob* View(Mob* mob) { return reinterpret_cast<RunMob*>(mob); }

// A remote fighter that replays the received animations.
inline bool IsMobReplayed(Mob* mob) { return IsMobRemote(mob) != 0 && View(mob)->m_replayMode273c == 1; }

__forceinline float MobHeight(Mob* mob) {
    Eva::EmVector center;
    MobGetCenterPos(mob, &center);
    return center.y - MobGetGroundHeight(mob);
}
inline float LengthSq(Eva::EmVector v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

inline float VecX(__m128 v) { return _mm_cvtss_f32(v); }
inline float VecZ(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(2, 2, 2, 2))); }
inline float VecW(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3))); }

inline int Bit(std::uint32_t v, int n) { return (v & (1u << n)) ? 1 : 0; }

// Scales the vector to unit length in the xz plane.
inline void NormalizeXZ(Eva::EmVector& v) {
    float len = sqrtf(v.x * v.x + v.z * v.z);
    if (len != 0.0f) {
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(1.0f / len));
    }
}
inline bool IsStrafeBac(int bacId) { return bacId >= 3 && bacId <= 6; }

inline bool IsSameVector(const Eva::EmVector& a, const Eva::EmVector& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

inline float FastFabs(float x) {
    union {
        float f;
        std::uint32_t u;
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

// Guard dash actions (GUESS: names).
enum GuardDashBac {
    BAC_GUARD_DASH_START = 0x64,
    BAC_GUARD_DASH_LOOP = 0x65,
    BAC_GUARD_DASH_END = 0x66,
};

inline bool IsGuardState(int state) {
    return state == MOB_STATE_GUARD || state == MOB_STATE_DAMAGE_GUARD || state == MOB_STATE_JUST_GUARD;
}

static const float kFixedFramesPerSec = 3932160.0f;  // 60.0f * 65536.0f

inline Mob* LockTarget(Mob* mob) {
    int mode = View(mob)->m_lockOn1fd0.m_mode164;
    if (mode >= 2) {
        return nullptr;
    }
    if (mode < 0) {
        return nullptr;
    }
    return View(mob)->m_lockOn1fd0.m_target50;
}
#define HAS_DASH_TARGET()                                                                       \
    (MobHasLockOn(reinterpret_cast<std::uint8_t*>(m_mob08) + 0x400, LockTarget(m_mob08)) != 0 || \
     MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr ||                                  \
     MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr ||                                  \
     MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr)
inline void StepTimer(int& timer, float dt) {
    timer -= static_cast<int>(static_cast<std::int64_t>(dt * kFixedFramesPerSec));
}
inline int MobIsStaminaEmpty(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*, int);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x100 / 8])(mob, -1);
}
inline void MobDrainStamina(Mob* mob, float amount) {
    typedef void (__fastcall *Fn)(Mob*, float, Mob*, int, int, int);
    reinterpret_cast<Fn>((*reinterpret_cast<void***>(mob))[0x278 / 8])(mob, amount, mob, -1, -1, -1);
}

}  // namespace

// 0x14012cd70
MobShareStateGuardDash::MobShareStateGuardDash(Mob* mob) : MobStateShareBase(mob, MOB_STATE_GUARD_DASH, -1) {
    m_exitState28 = 0;
    Eva::EmVector w = Eva::EmMathConst::vW;
    _mm_storeu_ps(m_dashDir30, w.v);
    m_backDashTurn40 = 0;
    m_pad44 = 0;
    m_backDashTimer48 = 0;
    m_homingActive4c = 0;
    m_homingDist50 = 0.0f;
    m_pitchScale54 = 0.0f;
    m_prevBac58 = -1;
    m_savedAnimSpeed5c = 0.0f;
    m_trailTimer220 = 0;
    std::memset(m_trails60, 0, sizeof(m_trails60));
}

__forceinline void MobShareStateGuardDash::StopEffects() {
    if (m_mob08 != nullptr && m_exitState28 != MOB_STATE_BOOST_DASH) {
        GuardDashAura* aura = View(m_mob08)->m_auraA00;
        if (aura != nullptr) {
            MobAuraStop(aura);
        }
    }
    for (int i = 0; i < 56; ++i) {
        if (m_trails60[i] != nullptr) {
            Menu::sub_140361d00(m_trails60[i], 500);
            Menu::sub_140363bf0(m_trails60[i]);
            m_trails60[i] = nullptr;
        }
    }
}

// deleting 0x14012cde0
inline MobShareStateGuardDash::~MobShareStateGuardDash() {
    StopEffects();
}

// 0x14012ceb0
void MobShareStateGuardDash::OnExit() {
    StopEffects();
}

// 0x14011b7e0 is shared with other states that return 0.125.
float MobShareStateGuardDash::GetElapsedTime() {
    return 0.125f;
}

// 0x14012cf30
float MobShareStateGuardDash::vf06() {
    return 0.785398185f;  // 45 degrees
}

// 0x14012cf40
void MobShareStateGuardDash::OnEnter() {
    int prevBac = GetMobAction()->m_actionIdB8;
    MobStateShareBase::OnEnter();
    m_backDashTurn40 = 0;
    m_pad44 = 0;
    m_homingActive4c = 0;
    m_homingDist50 = 0.0f;
    m_pitchScale54 = 0.0f;
    m_prevBac58 = prevBac;
    m_savedAnimSpeed5c = View(m_mob08)->m_animSpeed12c8;
    m_trailTimer220 = 0;
    std::memset(m_trails60, 0, sizeof(m_trails60));

    if (IsMobReplayed(m_mob08)) {
        *reinterpret_cast<Eva::EmVector*>(m_dashDir30) = Eva::EmMathConst::vZero;
        return;
    }

    if (GetMobAction()->m_actionIdB8 != BAC_GUARD_DASH_LOOP && GetMobAction()->m_actionIdB8 != BAC_GUARD_DASH_END) {
        int has = GetMobAction()->HasActionEntry(BAC_GUARD_DASH_START);
        Mob* mob = m_mob08;
        if (has != 0 && !IsGuardState(View(mob)->m_prevState15c4)) {
            MobPlayAction(mob, BAC_GUARD_DASH_START);
        } else {
            MobPlayAction(mob, BAC_GUARD_DASH_LOOP);
        }
    }

    // The input direction goes through the variable that holds the target direction next.
    Eva::EmVector targetDir;
    *reinterpret_cast<Eva::EmVector*>(m_dashDir30) = *MobGetMoveInputDir(&targetDir, m_mob08);

    targetDir = Eva::EmMathConst::vW;
    int hasTarget = 0;
    if (MobHasLockOn(reinterpret_cast<std::uint8_t*>(m_mob08) + 0x400, LockTarget(m_mob08)) != 0) {
        hasTarget = 1;
        targetDir.v = _mm_sub_ps(View(m_mob08)->m_targetPos440.v, View(m_mob08)->m_selfPos430.v);
    }
    RunLockOn* lockOn = &View(m_mob08)->m_lockOn1fd0;
    if (MobGetSub1FD0A(lockOn) != nullptr || MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr ||
        MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        Eva::EmVector tmp;
        if (MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
            targetDir = *MobGetSub1FD0VecA(&View(m_mob08)->m_lockOn1fd0, &tmp);
            hasTarget = 1;
        }
        if (MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
            targetDir = *MobGetSub1FD0VecB(&View(m_mob08)->m_lockOn1fd0, &tmp);
            hasTarget = 1;
        }
        if (MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
            targetDir = *MobGetSub1FD0VecC(&View(m_mob08)->m_lockOn1fd0, &tmp);
            hasTarget = 1;
        }
    }

    if (hasTarget != 0 && IsTargetWithinDistSq(-1.0f) != 0 && ClassifyRelativeDir4(reinterpret_cast<const Eva::EmVector*>(m_dashDir30), &targetDir) == 1) {
        m_backDashTurn40 = 1;
        m_backDashTimer48 = 0x50000;
    }

    if (View(m_mob08)->m_prevState15c4 == MOB_STATE_JUMP) {
        MobSetFaceDir(m_mob08, reinterpret_cast<const Eva::EmVector*>(m_dashDir30), 1);
    } else if (m_backDashTurn40 == 0) {
        MobSetFaceDir(m_mob08, reinterpret_cast<const Eva::EmVector*>(m_dashDir30), 0);
    }
}

// 0x14012dc00
void MobShareStateGuardDash::UpdateTrails(float dt) {
    int bacId = View(m_mob08)->m_actionId1288;
    if (View(m_mob08)->m_animSpeed12c8 >= 1.5f) {
        if (m_trailTimer220 <= 0) {
            m_trailTimer220 = 0x140000;
            int slot = -1;
            for (unsigned int i = 0; i < 56; ++i) {
                if (m_trails60[i] == nullptr) {
                    slot = static_cast<int>(i);
                    break;
                }
            }
            if (slot >= 0) {
                m_trails60[slot] = Menu::sub_140362760(g_14157fa70->m_player08, 0);
                if (m_trails60[slot] != nullptr) {
                    Menu::sub_1403613f0(m_trails60[slot], 0x5f, 0, 0, 0, 0);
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
        Sound::Handle* trail = static_cast<Sound::Handle*>(m_trails60[i]);
        if (trail == nullptr) {
            continue;
        }
        if (trail->IsStopped() != 0) {
            Menu::sub_140363bf0(m_trails60[i]);
            m_trails60[i] = nullptr;
            continue;
        }
        Eva::EmVector pos;
        MobGetSoundPos(m_mob08, &pos);
        Eva::EmVector forward = View(m_mob08)->m_forward1cd0;
        Eva::EmCamera* camera = GetActiveCamera(g_runCameraManager14157f168);
        Eva::EmVector cameraPos;
        Eva::EmVector cameraDir;
        std::memset(&cameraPos, 0, sizeof(cameraPos));
        std::memset(&cameraDir, 0, sizeof(cameraDir));
        if (camera != nullptr) {
            cameraPos = camera->GetPosition();
            cameraDir.v = _mm_sub_ps(camera->GetInterest().v, cameraPos.v);
        }
        static_cast<Sound::Handle*>(m_trails60[i])->SetSourceTransform(&pos, &forward);
        static_cast<Sound::Handle*>(m_trails60[i])->SetListenerTransform(&cameraPos, &cameraDir);
        static_cast<Sound::Handle*>(m_trails60[i])->UpdateDistanceControl(&pos, &cameraPos, g_moveSoundRange140f6e4b8);
    }
    m_prevBac58 = bacId;
    m_savedAnimSpeed5c = View(m_mob08)->m_animSpeed12c8;
}

// 0x14012d210
int MobShareStateGuardDash::OnUpdate(float dt) {
    UpdateTrails(dt);
    int tilted = 0;
    int guardHeld = 0;
    if (IsStickTilted(g_stickDashTilt140f6e4f0) != 0) {
        tilted = 1;
    }
    Command* command = View(m_mob08)->m_command4e8;
    if (command != nullptr && command->vf09() != 0) {
        guardHeld = 1;
    }

    if (!IsMobReplayed(m_mob08)) {
        int next = CheckCancelTransition();
        if (next != 0) {
            m_exitState28 = next;
            return next;
        }
        if (GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_END && GetMobAction()->IsCurrentAnimFinished() != 0) {
            next = CheckMovementOrIdle(0, 0);
            m_exitState28 = next;
            return next;
        }
        if (GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_LOOP && tilted == 0 && guardHeld != 0) {
            return MOB_STATE_GUARD;
        }
    }
    if (!IsMobReplayed(m_mob08) && GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_START &&
        GetMobAction()->IsCurrentAnimFinished() != 0) {
        MobSetAirborne(m_mob08);
        MobPlayAction(m_mob08, BAC_GUARD_DASH_LOOP);
        m_backDashTurn40 = 0;
    }

    if (m_backDashTurn40 != 0) {
        if (m_backDashTimer48 <= 0) {
            MobSetFaceDir(m_mob08, reinterpret_cast<const Eva::EmVector*>(m_dashDir30), 1);
            m_backDashTurn40 = 0;
        }
        StepTimer(m_backDashTimer48, dt);
    }

    if (IsMobLocal(m_mob08) != 0) {
        bool stop;
        if (MobIsStaminaEmpty(m_mob08) != 0 && m_mob08->Func0CFFE0() == 0) {
            MobApplyStaminaBreak(m_mob08, -1.0f, 1);
            stop = true;
        } else if (m_mob08->Func0CFFE0() != 0 && GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_LOOP) {
            stop = true;
        } else if (tilted == 0 && GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_LOOP) {
            stop = true;
        } else {
            stop = guardHeld == 0 && GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_LOOP;
        }
        if (stop) {
            if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
                MobSetPitch(m_mob08, 0.0f, 0);
                MobSetGrounded(m_mob08);
            }
            MobPlayAction(m_mob08, BAC_GUARD_DASH_END);
        }
    }

    GuardDashAura* aura = View(m_mob08)->m_auraA00;
    if (aura != nullptr) {
        MobAuraStart(aura);
    }
    if (GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_LOOP) {
        MobDrainStamina(m_mob08, 0.16f);
    }
    UpdateSteering();
    if (m_homingActive4c != 0) {
        View(m_mob08)->m_turnRate1ce0 = 0.5f;
    } else {
        float rate = GetElapsedTime();
        View(m_mob08)->m_turnRate1ce0 = rate;
    }

    if (IsMobReplayed(m_mob08)) {
        return 0;
    }
    if (HAS_DASH_TARGET()) {
        if (m_homingActive4c != 0) {
            Eva::EmVector tmp;
            if (MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
                MobGetSub1FD0VecA(&View(m_mob08)->m_lockOn1fd0, &tmp);
            }
            if (MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
                MobGetSub1FD0VecB(&View(m_mob08)->m_lockOn1fd0, &tmp);
            }
            if (MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
                MobGetSub1FD0VecC(&View(m_mob08)->m_lockOn1fd0, &tmp);
            }
            FaceTargetPitchOnly();
            MobSetPitch(m_mob08, WrapAngleRad(View(m_mob08)->m_targetPitch1cbc) * m_pitchScale54, 0);
        } else {
            MobSetPitch(m_mob08, 0.0f, 0);
        }
    } else if (IsMobLocal(m_mob08) != 0) {
        MobSetPitch(m_mob08, 0.0f, 0);
    }

    if (GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_END) {
        RunPad* pad = *reinterpret_cast<RunPad**>(reinterpret_cast<std::uint8_t*>(View(m_mob08)->m_command4e8) + 0xd48);
        if (pad != nullptr && pad->m_button18->IsActive() != 0 && pad->m_buttonA8->IsActive() != 0) {
            return 0;
        }
    }
    UpdatePitchInput();
    return 0;
}

// 0x14012d6b0
void MobShareStateGuardDash::UpdateSteering() {
    m_homingActive4c = 0;
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    if (!HAS_DASH_TARGET()) {
        MobSetAnimSpeed(m_mob08, 1.0f);
        return;
    }

    Eva::EmVector toTarget;
    toTarget.v = _mm_sub_ps(View(m_mob08)->m_targetPos440.v, View(m_mob08)->m_selfPos430.v);
    if (MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        toTarget = *MobGetSub1FD0VecA(&View(m_mob08)->m_lockOn1fd0, &toTarget);
    }
    if (MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        toTarget = *MobGetSub1FD0VecB(&View(m_mob08)->m_lockOn1fd0, &toTarget);
    }
    if (MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        toTarget = *MobGetSub1FD0VecC(&View(m_mob08)->m_lockOn1fd0, &toTarget);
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
    float cone = cosf(g_guardDashHomingCone14158011c);
    if (dot >= cone) {
        m_homingActive4c = 1;
        float dist = sqrtf(toTarget.y * toTarget.y + toTarget.x * toTarget.x + toTarget.z * toTarget.z);
        m_homingDist50 = dist;
        float near = 0.1f;
        float ratio = dist / g_guardDashHomingRange140f6e50c;
        if (ratio >= near) {
            near = ratio < 1.0f ? ratio : 1.0f;
        }
        float scale = (dot - cone) / (1.0f - cone);
        scale *= scale;
        m_pitchScale54 = scale;
        float speed = GetMobAction()->m_actionIdB8 == BAC_GUARD_DASH_LOOP ? scale * near + 1.0f : 1.0f;
        MobSetAnimSpeed(m_mob08, speed);
    } else {
        MobSetAnimSpeed(m_mob08, 1.0f);
    }
}

// 0x14012da40
void MobShareStateGuardDash::UpdatePitchInput() {
    if (IsMobRemote(m_mob08) != 0) {
        return;
    }
    if (View(m_mob08)->m_flags78 & 0x1000u) {
        return;
    }
    Command* command = View(m_mob08)->m_command4e8;
    if (command == nullptr) {
        return;
    }
    if (command->vf06(BCM_BTN_DESCEND) != 0) {
        float pitch = WrapAngleRad(View(m_mob08)->m_pitch1cb8);
        float ratio = Clamp01(FastFabs(pitch) / g_guardDashMaxPitch141487d9c);
        float ease = 1.0f - ratio;
        pitch += ease * -0.4f;
        float height = MobHeight(m_mob08);
        if (pitch < 0.0f && height < 3.0f) {
            if (height < 0.25f) {
                pitch = 0.0f;
            } else {
                pitch *= (height - 0.25f) * (1.0f / 2.75f);
            }
        }
        float lowest = -g_guardDashMaxPitch141487d9c;
        MobSetPitch(m_mob08, lowest > pitch ? lowest : pitch, 0);
    } else if (CanEnterJumpHeld() != 0) {
        float pitch = WrapAngleRad(View(m_mob08)->m_pitch1cb8);
        float ratio = Clamp01(FastFabs(pitch) / g_guardDashMaxPitch141487d9c);
        pitch += (1.0f - ratio) * 0.4f;
        MobSetPitch(m_mob08, pitch < g_guardDashMaxPitch141487d9c ? pitch : g_guardDashMaxPitch141487d9c, 0);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
