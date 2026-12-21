#include "Game/Battle/MobShareStateRun.h"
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
extern float g_runMaxPitch141487dfc;       // 0x141487dfc (30 degrees)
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

}  // namespace

// 0x14012e720
void MobShareStateRun::UpdateFacing() {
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

// 0x14012e7c0
void MobShareStateRun::UpdateVerticalInput() {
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

inline void MobShareStateRun::ResetMembers() {
    m_chargedMove28 = 0;
    m_freeRun2c = 0;
    m_rising30 = 0;
    m_falling34 = 0;
    m_stepFoot38 = 0;
    m_stepPlaying3c = 0;
    m_stepSerial40 = 0;
    m_stepBac44 = 0;
    m_sinceTurn48 = 0.0f;
}

// 0x140131f80
// Retail passes the boost dash id here, not MOB_STATE_RUN.
MobShareStateRun::MobShareStateRun(Mob* mob) : MobStateShareBase(mob, MOB_STATE_BOOST_DASH, -1) {
    ResetMembers();
    m_prevBac4c = -1;
    m_strafeSound50 = nullptr;
}

// 0x140132050
void MobShareStateRun::OnExit() {
    if (m_strafeSound50 != nullptr) {
        Menu::sub_140361d00(m_strafeSound50, 500);
        Menu::sub_140363bf0(m_strafeSound50);
        m_strafeSound50 = nullptr;
    }
    MobSoundPlay(View(m_mob08)->m_soundMgr9d8, 0, 0x5b, 0);
}

// 0x1401320a0
float MobShareStateRun::GetElapsedTime() {
    if (MobGetGuardMoveMode(m_mob08) == 0xc) {
        return 0.025f;
    }
    if ((View(m_mob08)->m_flags54 & 0x30u) != 0 && View(m_mob08)->m_lockOn1fd0.GetTarget() == nullptr &&
        MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) == nullptr &&
        MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) == nullptr) {
        return 0.125f;
    }
    return 0.25f;
}

// 0x140132130
float MobShareStateRun::vf06() {
    if (MobGetGuardMoveMode(m_mob08) == 0xc) {
        return 0.0f;
    }
    if (View(m_mob08)->m_flags54 & 0x30u) {
        return 0.174532920f;  // 10 degrees
    }
    return 0.436332315f;      // 25 degrees
}

__forceinline void MobShareStateRun::StartMotionBlend() {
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

// 0x140132180
void MobShareStateRun::OnEnter() {
    MobStateShareBase::OnEnter();
    Mob* mob = m_mob08;
    ResetMembers();
    m_prevBac4c = View(mob)->m_actionId1288;
    m_strafeSound50 = nullptr;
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
    if (m_rising30 != 0 || m_falling34 != 0) {
        StartMotionBlend();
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
    m_stepBac44 = 0xfa;
    m_stepFoot38 = -1;
    m_stepPlaying3c = 0;
    m_stepSerial40 = View(m_mob08)->m_stepSerial187c;
    m_sinceTurn48 = 0.0f;
}

// 0x1401322f0
int MobShareStateRun::OnUpdate(float dt) {
    if (View(m_mob08)->m_actionId1288 == 0xcc) {
        return 0;
    }
    float tilt = View(m_mob08)->m_command4e8->GetStickTilt();
    if (IsMobRemote(m_mob08) != 0) {
        tilt = 1.0f;
    }
    m_stateTimer14 += dt;
    m_sinceTurn48 += dt;
    UpdateStrafeSound();
    UpdateVerticalInput();
    UpdateFacing();
    UpdateSteps();
    if (m_falling34 != 0) {
        RunPad* pad = MobGetPad(m_mob08);
        if (pad->m_button18->IsActive() != 0 && pad->m_buttonB0->IsActive() != 0) {
            m_falling34 = 0;
        }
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
        if (next != MOB_STATE_OVERLIMIT) {
            RunPad* pad = MobGetPad(m_mob08);
            if (pad != nullptr && pad->m_button18->IsActive() != 0 && pad->m_buttonB0->IsActive() != 0) {
                m_rising30 = 0;
                m_falling34 = 0;
                next = 0;
            }
        }
        if (next != 0) {
            if (MobGetGuardMoveMode(m_mob08) == 0xb && next == MOB_STATE_GUARD) {
                return MOB_STATE_GUARD_RUN;
            }
            return next;
        }
    } else if (IsMobLocal(m_mob08) != 0 && View(m_mob08)->m_stepActive1878 == 0 && IsStickTilted(g_stickKeepRunTilt140f6e4f4) == 0) {
        if (m_chargedMove28 == 0) {
            if (m_rising30 != 0) {
                return MOB_STATE_RISE;
            }
            if (m_falling34 != 0) {
                return MOB_STATE_FALL;
            }
        }
        return MOB_STATE_FW;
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
    if (SelectMoveBac(0) != 0) {
        StartMotionBlend();
        UpdateFacing();
    }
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

// 0x1401325f0
int MobShareStateRun::SelectMoveBac(int entering) {
    Eva::EmVector tmp;
    if (IsMobReplayed(m_mob08)) {
        return 0;
    }
    if (entering == 0 && m_stateTimer14 < 0.133333340f) {
        return 0;
    }
    if (View(m_mob08)->m_stepActive1878 != 0) {
        int foot = m_stepFoot38;
        if (foot >= 0) {
            int stepBac = m_stepBac44 + foot;
            if (stepBac == GetMobAction()->m_actionIdB8) {
                return 0;
            }
        }
    }

    int free;
    if (View(m_mob08)->m_flags78 & 0x1000u) {
        free = 1;
    } else if (m_chargedMove28 != 0) {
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
            if (m_sinceTurn48 >= 0.5f) {
                m_freeRun2c = 1;
                m_sinceTurn48 = 0.0f;
            }
        } else {
            switch (MobGetControlKind(m_mob08)) {
            default:
                m_freeRun2c = 1;
                m_sinceTurn48 = 0.0f;
                break;
            case 1:
            case 3:
                if (View(m_mob08)->m_subState11a0->m_kind78 != 0x60) {
                    m_freeRun2c = 1;
                }
                m_sinceTurn48 = 0.0f;
                break;
            }
        }
    } else {
        int near = (View(m_mob08)->m_flags64 & 1u) != 0 ? 1 : IsTargetWithinDistSq(-1.0f);
        Mob* mob = m_mob08;
        if (near != 0) {
            if (LockTarget(mob) == nullptr) {
                m_freeRun2c = 0;
                m_sinceTurn48 = 0.0f;
            } else if (m_sinceTurn48 >= 0.5f) {
                m_freeRun2c = 0;
                m_sinceTurn48 = 0.0f;
            }
        }
    }

    if (m_freeRun2c != 0) {
        int bacId;
        if (View(m_mob08)->m_flags78 & 0x1000u) {
            MobSetGrounded(m_mob08);
            bacId = 2;
        } else if (m_rising30 == 0 && m_falling34 == 0) {
            if (m_chargedMove28 == 0 && MobGetGuardMoveMode(m_mob08) != 0xc &&
                (View(m_mob08)->m_flags1cf4 & 4u) != 0) {
                MobSetAirborne(m_mob08);
                bacId = 0xc1;
            } else {
                const std::uint64_t& forceAir = MobGetStatusFlags(m_mob08) & 0x10u;
                if (forceAir != 0) {
                    MobSetAirborne(m_mob08);
                } else if (MobCheckGroundContact(m_mob08, 0) != 0) {
                    MobSetGrounded(m_mob08);
                } else {
                    MobSetAirborne(m_mob08);
                }
                bacId = GetIdleBacId();
            }
        } else {
            MobSetAirborne(m_mob08);
            bacId = GetIdleBacId();
        }
        if (bacId == GetMobAction()->m_actionIdB8) {
            return 0;
        }
        m_stateTimer14 = 0.0f;
        if (IsMobLocal(m_mob08) == 0) {
            return 0;
        }
        MobPlayAction(m_mob08, bacId);
        Eva::EmVector dir = *MobGetMoveInputDir(&tmp, m_mob08);
        MobSetFaceDir(m_mob08, &dir, 0);
        int frame = View(m_mob08)->m_frameStep84;
        GetMobAction()->PreviewMovementAtOffset(frame);
        return 1;
    }

    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    Eva::EmVector dir = *MobGetMoveInputDir(&tmp, m_mob08);
    Eva::EmVector toTarget;
    __m128 diff = _mm_sub_ps(View(m_mob08)->m_targetPos440.v, View(m_mob08)->m_selfPos430.v);
    toTarget.x = VecX(diff);
    toTarget.y = 0.0f;
    toTarget.z = VecZ(diff);
    toTarget.w = VecW(diff);
    if (MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        toTarget = *MobGetSub1FD0VecA(&View(m_mob08)->m_lockOn1fd0, &tmp);
        toTarget.y = 0.0f;
    }
    if (MobGetSub1FD0B(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        toTarget = *MobGetSub1FD0VecB(&View(m_mob08)->m_lockOn1fd0, &tmp);
        toTarget.y = 0.0f;
    }
    if (MobGetSub1FD0C(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        toTarget = *MobGetSub1FD0VecC(&View(m_mob08)->m_lockOn1fd0, &tmp);
        toTarget.y = 0.0f;
    }

    int bacId = 3;
    if (m_chargedMove28 == 0) {
        switch (ClassifyRelativeDir4(&toTarget, &dir)) {
        case 1:
            bacId = 4;
            break;
        case 2:
            bacId = 5;
            break;
        case 3:
            bacId = 6;
            break;
        }
    }
    MobSetAirborne(m_mob08);
    if (bacId == GetMobAction()->m_actionIdB8) {
        return 0;
    }
    int prevBac = View(m_mob08)->m_actionId1288;
    m_stateTimer14 = 0.0f;
    MobPlayAction(m_mob08, bacId);
    int blend = 0;
    if (entering != 0) {
        if (MobIsLinkedMoveBac(m_mob08, prevBac) != 0) {
            blend = 1;
        }
    } else if (IsStrafeBac(prevBac)) {
        blend = 1;
    }
    if (blend != 0) {
        GetMobAction()->vf00();
        RunBody* body = View(m_mob08)->m_body4d8;
        if (body != nullptr) {
            RunMotion* motion = body->GetMotion340(-1);
            if (motion != nullptr) {
                motion->m_blend7c = Clamp01(motion->m_unk40 - motion->m_blendRate44);
            }
            body->SetMotionParam10(0.0f);
        }
    } else {
        int frame = View(m_mob08)->m_frameStep84;
        GetMobAction()->PreviewMovementAtOffset(frame);
    }
    return 1;
}

inline void MobShareStateRun::EndSteps() {
    RunMob* mob = View(m_mob08);
    mob->m_stepActive1878 = 0;
    mob->m_stepSerial187c = 0;
    m_stepBac44 = 0xfa;
    m_stepFoot38 = m_stepFoot38 == 0;
    m_stepPlaying3c = 0;
    m_stepSerial40 = View(m_mob08)->m_stepSerial187c;
}

// 0x140132b20
void MobShareStateRun::UpdateSteps() {
    if (IsMobReplayed(m_mob08)) {
        return;
    }
    if (View(m_mob08)->m_stepActive1878 == 0) {
        m_stepPlaying3c = 0;
        return;
    }

    Eva::EmVector dir;
    {
        Eva::EmVector input;
        dir = *MobGetMoveInputDir(&input, m_mob08);
    }
    Eva::EmVector toTarget;
    __m128 diff = _mm_sub_ps(View(m_mob08)->m_targetPos440.v, View(m_mob08)->m_selfPos430.v);
    toTarget.x = VecX(diff);
    toTarget.y = 0.0f;
    toTarget.z = VecZ(diff);
    toTarget.w = VecW(diff);

    if (m_stepSerial40 != View(m_mob08)->m_stepSerial187c) {
        m_stepSerial40 = View(m_mob08)->m_stepSerial187c;
        switch (View(m_mob08)->m_actionId1288) {
        case 3:
            m_stepBac44 = 0xfa;
            break;
        case 4:
            m_stepBac44 = 0xfc;
            break;
        case 5:
            m_stepBac44 = 0xfe;
            break;
        case 6:
            m_stepBac44 = 0x100;
            break;
        case 0xfa:
        case 0xfb:
        case 0xfc:
        case 0xfd:
        case 0xfe:
        case 0xff:
        case 0x100:
        case 0x101:
            break;
        default:
            m_stepBac44 = 0xfa;
            break;
        }
        Eva::EmVector move;
        Eva::EmVector velocity;
        MobMoveToVelocity(m_mob08, &velocity, MobGetFrameMove(m_mob08, &move));
        velocity.y = 0.0f;
        if (IsSameVector(velocity, Eva::EmMathConst::vZero)) {
            m_stepBac44 = 0xfa;
        }
        m_stepPlaying3c = 0;
        m_stepFoot38 = m_stepFoot38 == 0;
    }

    switch (m_stepPlaying3c) {
    case 0: {
        MobPlayAction(m_mob08, m_stepBac44 + m_stepFoot38);
        Eva::EmVector move;
        Eva::EmVector velocity;
        MobMoveToVelocity(m_mob08, &velocity, MobGetFrameMove(m_mob08, &move));
        View(m_mob08)->m_flags54 |= 0x1000u;
        float lengthSq = LengthSq(velocity);
        if (lengthSq > 0.0225f) {
            float length = std::sqrt(lengthSq);
            if (length != 0.0f) {
                velocity.v = _mm_mul_ps(velocity.v, _mm_set1_ps(1.0f / length));
            }
            velocity.v = _mm_mul_ps(velocity.v, _mm_set1_ps(0.15f));
        }
        if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
            MobSetGrounded(m_mob08);
        }
        View(m_mob08)->m_velocity1a90 = velocity;
        View(m_mob08)->m_accel1aa0 = Eva::EmMathConst::vZero;
        m_stepPlaying3c = 1;
        break;
    }
    case 1:
        if (reinterpret_cast<MobAction*>(View(m_mob08)->m_action11d0)->IsCurrentAnimFinished() != 0) {
            EndSteps();
        }
        break;
    }

    if (MobGetSub1FD0A(&View(m_mob08)->m_lockOn1fd0) != nullptr) {
        Eva::EmVector lockDir;
        toTarget = *MobGetSub1FD0VecA(&View(m_mob08)->m_lockOn1fd0, &lockDir);
        toTarget.y = 0.0f;
    }
    int turned = 0;
    if (!IsSameVector(dir, Eva::EmMathConst::vZero)) {
        switch (ClassifyRelativeDir4(&toTarget, &dir)) {
        case 0:
            turned = m_stepBac44 != 0xfa;
            break;
        case 1:
            turned = m_stepBac44 != 0xfc;
            break;
        case 2:
            turned = m_stepBac44 != 0xfe;
            break;
        case 3:
            turned = m_stepBac44 != 0x100;
            break;
        default:
            turned = m_stepBac44 == 0xfa;
            break;
        }
    }
    if (m_stepSerial40 <= 1) {
        RunMotion* motion = View(m_mob08)->m_body4d8->GetMotion340(-1);
        if (motion != nullptr && motion->m_unk78 < 20.0f) {
            return;
        }
    } else if (IsSameVector(dir, Eva::EmMathConst::vZero)) {
        turned = 1;
    }
    if (turned != 0) {
        EndSteps();
    }
}

// 0x140133070
void MobShareStateRun::UpdatePitchInput() {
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
        float ratio = Clamp01(FastFabs(pitch) / g_runMaxPitch141487dfc);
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
        float lowest = -g_runMaxPitch141487dfc;
        MobSetPitch(m_mob08, lowest > pitch ? lowest : pitch, 0);
    } else if (CanEnterJumpHeld() != 0) {
        float pitch = WrapAngleRad(View(m_mob08)->m_pitch1cb8);
        float ratio = Clamp01(FastFabs(pitch) / g_runMaxPitch141487dfc);
        pitch += (1.0f - ratio) * 0.12f;
        MobSetPitch(m_mob08, pitch < g_runMaxPitch141487dfc ? pitch : g_runMaxPitch141487dfc, 0);
    }
}

// 0x140133230
void MobShareStateRun::UpdateVerticalMove() {
    if (View(m_mob08)->m_stepActive1878 != 0) {
        return;
    }
    if (m_rising30 == 0 && (m_falling34 == 0 || MobCheckGroundContact(m_mob08, 0) != 0)) {
        View(m_mob08)->m_flags54 &= ~0x1000u;
        View(m_mob08)->m_velocity1a90 = Eva::EmMathConst::vZero;
    } else {
        View(m_mob08)->m_flags54 |= 0x1000u;
        View(m_mob08)->m_velocity1a90 =
            m_rising30 != 0 ? Eva::EmVector(0.0f, 0.125f, 0.0f, 0.0f) : Eva::EmVector(-0.0f, -0.125f, -0.0f, -0.0f);
    }
    View(m_mob08)->m_accel1aa0 = Eva::EmMathConst::vZero;
}

// 0x1401332e0
void MobShareStateRun::UpdateStrafeSound() {
    int bacId = View(m_mob08)->m_actionId1288;
    void* soundMgr = View(m_mob08)->m_soundMgr9d8;
    if (bacId != m_prevBac4c) {
        if (IsStrafeBac(bacId) && IsStrafeBac(m_prevBac4c)) {
            MobSoundPlay(soundMgr, 0, 0x5a, 0);
        }
        if (!IsStrafeBac(m_prevBac4c) && IsStrafeBac(bacId)) {
            if (m_strafeSound50 == nullptr) {
                m_strafeSound50 = Menu::sub_140362760(g_14157fa70->m_player08, 0);
                if (m_strafeSound50 != nullptr) {
                    Menu::sub_1403613f0(m_strafeSound50, 0x59, 0, 0, 0, 0);
                }
            }
            MobSoundPlay(soundMgr, 0, 0x5a, 0);
        }
        if (IsStrafeBac(m_prevBac4c) && !IsStrafeBac(bacId)) {
            if (m_strafeSound50 != nullptr) {
                Menu::sub_140361d00(m_strafeSound50, 500);
                Menu::sub_140363bf0(m_strafeSound50);
                m_strafeSound50 = nullptr;
            }
            MobSoundPlay(soundMgr, 0, 0x5b, 0);
        }
    }
    if (m_strafeSound50 != nullptr) {
        Eva::EmVector pos;
        MobGetSoundPos(m_mob08, &pos);
        Eva::EmVector forward = View(m_mob08)->m_forward1cd0;
        Eva::EmCamera* camera = GetActiveCamera(g_runCameraManager14157f168);
        Eva::EmVector cameraPos = Eva::EmMathConst::vZero;
        Eva::EmVector cameraDir = Eva::EmMathConst::vZero;
        if (camera != nullptr) {
            cameraPos = camera->GetPosition();
            cameraDir.v = _mm_sub_ps(camera->GetInterest().v, cameraPos.v);
        }
        static_cast<Sound::Handle*>(m_strafeSound50)->SetSourceTransform(&pos, &forward);
        static_cast<Sound::Handle*>(m_strafeSound50)->SetListenerTransform(&cameraPos, &cameraDir);
        static_cast<Sound::Handle*>(m_strafeSound50)->UpdateDistanceControl(&pos, &cameraPos, g_moveSoundRange140f6e4b8);
    }
    m_prevBac4c = bacId;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
