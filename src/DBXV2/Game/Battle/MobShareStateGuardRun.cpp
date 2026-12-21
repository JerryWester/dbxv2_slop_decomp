#include "Game/Battle/MobShareStateGuardRun.h"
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
    std::uint8_t m_pad20[0x90];
    RunPadButton* m_buttonB0;  // +0xb0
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
extern float g_guardRunMaxPitch141487da4;  // 0x141487da4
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
    std::uint8_t m_pad09e0[0x7c0];
    RunSubState* m_subState11a0;     // +0x11a0
    std::uint8_t m_pad11a8[0x28];
    std::uint8_t m_action11d0[0xb8]; // +0x11d0 MobAction
    int m_actionId1288;              // +0x1288
    std::uint8_t m_pad128c[0x338];
    int m_prevState15c4;             // +0x15c4
    std::uint8_t m_pad15c8[0x2b0];
    int m_stepActive1878;            // +0x1878
    int m_stepSerial187c;            // +0x187c
    std::uint8_t m_pad1880[0x210];
    Eva::EmVector m_velocity1a90;    // +0x1a90
    Eva::EmVector m_accel1aa0;       // +0x1aa0
    std::uint8_t m_pad1ab0[0x208];
    float m_pitch1cb8;               // +0x1cb8
    std::uint8_t m_pad1cbc[0x14];
    Eva::EmVector m_forward1cd0;     // +0x1cd0
    std::uint8_t m_pad1ce0[0x14];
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

inline Mob* LockTarget(Mob* mob) {
    int mode = View(mob)->m_lockOn1fd0.m_mode164;
    if (mode >= 2) {
        return nullptr;
    } else if (mode < 0) {
        return nullptr;
    }
    return View(mob)->m_lockOn1fd0.m_target50;
}
inline int Bit(std::uint32_t v, int n) { return (v & (1u << n)) ? 1 : 0; }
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

// Guard move actions (GUESS: names).
enum GuardRunBac {
    BAC_GUARD_MOVE_START = 0x69,
    BAC_GUARD_MOVE_LOOP = 0x6a,
    BAC_GUARD_MOVE_END = 0x6b,
};

}  // namespace

// 0x14012e720 (folded with MobShareStateGuardRun::UpdateFacing, which keeps the address)
void MobShareStateGuardRun::UpdateFacing() {
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    if (m_rising30 == 0 && m_falling34 == 0) {
        if (m_freeRun2c == 0) {
            FaceTarget((View(m_mob08)->m_flags54 & 0x30u) != 0, 1);
        } else {
            MobSetPitch(m_mob08, 0.0f, 0);
        }
    } else {
        FaceTarget(0, m_freeRun2c == 0);
    }
}

// 0x14012e7c0 (folded with MobShareStateGuardRun::UpdateVerticalInput)
void MobShareStateGuardRun::UpdateVerticalInput() {
    if (IsMobLocal(m_mob08) != 0) {
        Command* command = View(m_mob08)->m_command4e8;
        if (command != nullptr) {
            if (command->vf15() == 0) {
                m_rising30 = 0;
            }
            if (command->vf17() == 0) {
                m_falling34 = 0;
            }
        }
    } else if (IsMobReplayed(m_mob08)) {
        std::uint32_t input = View(m_mob08)->m_replayInput2774;
        m_rising30 = 0;
        m_falling34 = 0;
        if (Bit(input, 8)) {
            m_rising30 = 1;
        } else if (Bit(input, 9)) {
            m_falling34 = 1;
        } else {
            m_falling34 = 0;
        }
    }
    if (!IsMobReplayed(m_mob08) && m_falling34 != 0 && (View(m_mob08)->m_flags54 & 0x30u) == 0) {
        m_falling34 = 0;
    }
}

inline void MobShareStateGuardRun::ResetMembers() {
    m_chargedMove28 = 0;
    m_freeRun2c = 0;
    m_rising30 = 0;
    m_falling34 = 0;
    m_sinceTurn38 = 0.0f;
}

// 0x14012ddf0
MobShareStateGuardRun::MobShareStateGuardRun(Mob* mob) : MobStateShareBase(mob, MOB_STATE_GUARD_RUN, -1) {
    ResetMembers();
    m_prevBac3c = -1;
    m_moveSound40 = nullptr;
}

inline void MobShareStateGuardRun::StopMoveSound() {
    if (m_moveSound40 != nullptr) {
        Menu::sub_140361d00(m_moveSound40, 500);
        Menu::sub_140363bf0(m_moveSound40);
        m_moveSound40 = nullptr;
    }
}

// deleting 0x14012de40
inline MobShareStateGuardRun::~MobShareStateGuardRun() {
    StopMoveSound();
}

// 0x14012dec0
void MobShareStateGuardRun::OnExit() {
    StopMoveSound();
    MobSoundPlay(View(m_mob08)->m_soundMgr9d8, 0, 0x5b, 0);
}

// 0x14012df10
float MobShareStateGuardRun::GetElapsedTime() {
    if ((View(m_mob08)->m_flags54 & 0x30u) != 0 && View(m_mob08)->m_lockOn1fd0.GetTarget() == nullptr &&
        MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) == nullptr &&
        MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) == nullptr) {
        return 0.125f;
    }
    return 0.25f;
}

// 0x14012df80
float MobShareStateGuardRun::vf06() {
    if (View(m_mob08)->m_flags54 & 0x30u) {
        return 0.174532920f;  // 10 degrees
    }
    return 0.436332315f;      // 25 degrees
}

// 0x14012dfa0
void MobShareStateGuardRun::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    ResetMembers();
    m_prevBac3c = View(mob)->m_actionId1288;
    m_moveSound40 = nullptr;
    if (IsMobReplayed(mob)) {
        return;
    }

    int prevState = View(m_mob08)->m_prevState15c4;
    if (prevState == MOB_STATE_RISE) {
        m_rising30 = 1;
    } else if (prevState == MOB_STATE_FALL) {
        m_falling34 = 1;
    }
    UpdateVerticalInput();
    if (MobGetGuardMoveMode(m_mob08) == 0xb) {
        m_chargedMove28 = 1;
    }
    SelectMoveBac(1);
    // Coming from a guard, the start of the action is skipped.
    MobPlayAction(m_mob08, (View(m_mob08)->m_prevState15c4 == MOB_STATE_GUARD ? 1 : 0) + BAC_GUARD_MOVE_START);
    if (m_rising30 != 0 || m_falling34 != 0) {
        RunBody* body = View(m_mob08)->m_body4d8;
        if (body != nullptr) {
            RunMotion* motion = body->GetMotion340(-1);
            if (motion != nullptr) {
                float blend = 0.0f;
                float rate = 0.05f;
                ComputeMotionBlendParams(&blend, &rate);
                motion->m_blend7c = blend;
                motion->m_blendRate44 = rate;
            }
        }
    }
    UpdateVerticalMove();
    UpdateFacing();
    if (m_freeRun2c != 0) {
        RunMob* view = View(m_mob08);
        view->m_flags54 = view->m_flags54 & ~0x200u;
    } else {
        RunMob* view = View(m_mob08);
        view->m_flags54 = view->m_flags54 | 0x200u;
    }
    m_sinceTurn38 = 0.0f;
}

inline void MobShareStateGuardRun::UpdateMoveSound() {
    int bacId = View(m_mob08)->m_actionId1288;
    if (m_moveSound40 != nullptr) {
        Eva::EmVector pos;
        MobGetSoundPos(m_mob08, &pos);
        Eva::EmVector forward = View(m_mob08)->m_forward1cd0;
        Eva::EmCamera* camera = GetActiveCamera(g_runCameraManager14157f168);
        Eva::EmVector cameraPos;
        Eva::EmVector cameraDir;
        if (camera != nullptr) {
            cameraPos = camera->GetPosition();
            cameraDir.v = _mm_sub_ps(camera->GetInterest().v, cameraPos.v);
        }
        static_cast<Sound::Handle*>(m_moveSound40)->SetSourceTransform(&pos, &forward);
        static_cast<Sound::Handle*>(m_moveSound40)->SetListenerTransform(&cameraPos, &cameraDir);
        static_cast<Sound::Handle*>(m_moveSound40)->UpdateDistanceControl(&pos, &cameraPos, g_moveSoundRange140f6e4b8);
    }
    m_prevBac3c = bacId;
}

// 0x14012e110
int MobShareStateGuardRun::OnUpdate(float dt) {
    Command* command = View(m_mob08)->m_command4e8;
    float tilt = command->GetStickTilt();
    if (IsMobRemote(m_mob08) != 0) {
        tilt = 1.0f;
    }
    m_stateTimer14 += dt;
    m_sinceTurn38 += dt;
    UpdateMoveSound();
    UpdateVerticalInput();
    UpdateFacing();
    if (m_falling34 != 0) {
        RunPad* pad = MobGetPad(m_mob08);
        if (pad->m_button18->IsActive() != 0 && pad->m_buttonB0->IsActive() != 0) {
            m_falling34 = 0;
        }
    }
    if (MobGetGuardMoveMode(m_mob08) == 0xb && CanEnterBoostDash() != 0) {
        return MOB_STATE_GUARD_DASH;
    }

    int next = CheckMovementTransition(0, 0, 0);
    if (next != 0) {
        IsStickTilted(g_stickKeepRunTilt140f6e4f4);
        switch (next) {
        case MOB_STATE_RISE:
            if (tilt > 0.0f) {
                m_rising30 = 1;
                next = 0;
            }
            break;
        case MOB_STATE_FALL:
            if (tilt > 0.0f) {
                m_falling34 = 1;
                next = 0;
            }
            break;
        }
        RunPad* pad = MobGetPad(m_mob08);
        if (pad != nullptr && pad->m_button18->IsActive() != 0 && pad->m_buttonB0->IsActive() != 0) {
            m_rising30 = 0;
            m_falling34 = 0;
            next = 0;
        }
    }
    if (IsMobLocal(m_mob08) != 0) {
        if (IsStickTilted(g_stickKeepRunTilt140f6e4f4) == 0) {
            if (m_chargedMove28 != 0 && next != 0) {
                return next;
            }
            return MOB_STATE_FW;
        }
        MobAction* action = GetMobAction();
        switch (action->m_actionIdB8) {
        case BAC_GUARD_MOVE_START:
            if (action->IsCurrentAnimFinished() != 0) {
                MobPlayAction(m_mob08, BAC_GUARD_MOVE_LOOP);
            }
            break;
        case BAC_GUARD_MOVE_LOOP: {
            Command* command = View(m_mob08)->m_command4e8;
            if (command != nullptr && command->vf09() == 0) {
                MobPlayAction(m_mob08, BAC_GUARD_MOVE_END);
            }
            break;
        }
        case BAC_GUARD_MOVE_END:
            if (action->IsCurrentAnimFinished() != 0) {
                return CheckMovementOrIdle(0, 0);
            }
            break;
        }
    }

    if (m_falling34 != 0) {
        m_rising30 = 0;
    }
    if (MobCheckGroundContact(m_mob08, 0) != 0) {
        m_falling34 = 0;
    }
    if (m_falling34 != 0) {
        View(m_mob08)->m_flags70 |= 0x200u;
    } else if (m_rising30 != 0) {
        View(m_mob08)->m_flags70 |= 0x400u;
    }
    RunBody* body = View(m_mob08)->m_body4d8;
    if (body != nullptr) {
        body->SetStickTilt298(tilt);
    }
    SelectMoveBac(0);
    if (m_freeRun2c != 0) {
        RunMob* view = View(m_mob08);
        view->m_flags54 = view->m_flags54 & ~0x200u;
    } else {
        RunMob* view = View(m_mob08);
        view->m_flags54 = view->m_flags54 | 0x200u;
    }
    if (m_chargedMove28 != 0) {
        UpdatePitchInput();
    } else {
        UpdateVerticalMove();
    }
    return 0;
}

// 0x14012e490
void MobShareStateGuardRun::SelectMoveBac(int entering) {
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    if (entering == 0 && m_stateTimer14 < 0.133333340f) {
        return;
    }

    int free;
    if (View(m_mob08)->m_flags78 & 0x1000u) {
        free = 1;
    } else if (View(m_mob08)->m_lockOn1fd0.GetTarget() == nullptr &&
               MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) == nullptr &&
               MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) == nullptr &&
               MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) == nullptr) {
        free = 1;
    } else {
        free = IsTargetBeyondDistSq(-1.0f);
    }

    if (free != 0) {
        int locked = (View(m_mob08)->m_lockOn1fd0.GetTarget() != nullptr ||
                      MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr ||
                      MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr)
                         ? (View(m_mob08)->m_flags54 & 0x30u) != 0
                         : 0;
        if (locked != 0) {
            if (m_sinceTurn38 >= 0.5f) {
                m_freeRun2c = 1;
                m_sinceTurn38 = 0.0f;
            }
        } else {
            m_freeRun2c = 1;
            m_sinceTurn38 = 0.0f;
        }
    } else {
        int near = (View(m_mob08)->m_flags64 & 1u) != 0 ? 1 : IsTargetWithinDistSq(-1.0f);
        if (near != 0) {
            if (LockTarget(m_mob08) == nullptr) {
                m_freeRun2c = 0;
                m_sinceTurn38 = 0.0f;
            } else if (m_sinceTurn38 >= 0.5f) {
                m_freeRun2c = 0;
                m_sinceTurn38 = 0.0f;
            }
        }
    }

    if (m_freeRun2c != 0) {
        if (View(m_mob08)->m_flags78 & 0x1000u) {
            MobSetGrounded(m_mob08);
        } else if (m_rising30 != 0 || m_falling34 != 0) {
            MobSetAirborne(m_mob08);
        } else {
            const std::uint64_t& forceAir = MobGetStatusFlags(m_mob08) & 0x10u;
            if (forceAir != 0) {
                MobSetAirborne(m_mob08);
            } else if (MobCheckGroundContact(m_mob08, 0) != 0) {
                MobSetGrounded(m_mob08);
            } else {
                MobSetAirborne(m_mob08);
            }
        }
    } else {
        if (IsMobRemote(m_mob08) != 0) {
            return;
        }
        Eva::EmVector dir;
        MobGetMoveInputDir(&dir, m_mob08);
        if (MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
            MobGetSub1FD0VecA(&View(m_mob08)->m_lockOn1fd0, &dir);
        }
        if (MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
            MobGetSub1FD0VecB(&View(m_mob08)->m_lockOn1fd0, &dir);
        }
        if (MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
            MobGetSub1FD0VecC(&View(m_mob08)->m_lockOn1fd0, &dir);
        }
        MobSetAirborne(m_mob08);
    }
}

// 0x14012e8a0
void MobShareStateGuardRun::UpdatePitchInput() {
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
        float ratio = Clamp01(FastFabs(pitch) / g_guardRunMaxPitch141487da4);
        float ease = 1.0f - ratio;
        pitch += ease * -0.12f;
        float height = MobHeight(m_mob08);
        if (pitch < 0.0f && height < 3.0f) {
            if (height < 0.25f) {
                pitch = 0.0f;
            } else {
                pitch *= (height - 0.25f) * (1.0f / 2.75f);
            }
        }
        float lowest = -g_guardRunMaxPitch141487da4;
        MobSetPitch(m_mob08, lowest > pitch ? lowest : pitch, 0);
    } else if (CanEnterJumpHeld() != 0) {
        float pitch = WrapAngleRad(View(m_mob08)->m_pitch1cb8);
        float ratio = Clamp01(FastFabs(pitch) / g_guardRunMaxPitch141487da4);
        pitch += (1.0f - ratio) * 0.12f;
        MobSetPitch(m_mob08, pitch < g_guardRunMaxPitch141487da4 ? pitch : g_guardRunMaxPitch141487da4, 0);
    }
}

// 0x14012ea60
void MobShareStateGuardRun::UpdateVerticalMove() {
    if (m_rising30 == 0) {
        if (m_falling34 == 0 || MobCheckGroundContact(m_mob08, 0) != 0) {
            View(m_mob08)->m_flags54 &= ~0x1000u;
            View(m_mob08)->m_velocity1a90 = Eva::EmMathConst::vZero;
            View(m_mob08)->m_accel1aa0 = Eva::EmMathConst::vZero;
            return;
        }
    }
    View(m_mob08)->m_flags54 |= 0x1000u;
    View(m_mob08)->m_velocity1a90 = m_rising30 != 0 ? Eva::EmVector(0.0f, 0.125f, 0.0f, 0.0f) : Eva::EmVector(-0.0f, -0.125f, -0.0f, -0.0f);
    View(m_mob08)->m_accel1aa0 = Eva::EmMathConst::vZero;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
