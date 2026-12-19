#include "Game/Battle/MobShareStateBoostDash.h"
#include <cstring>
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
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
void MobRevertTransform(Mob* mob);                                             // 0x1400d0ed0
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
void MobOnDamageAirPostEnter(Mob* mob);                                        // 0x1400da800
void MobApplyStaminaBreak(Mob* mob, float value, int flag);                    // 0x1400d8f50
int MobCheckGroundContact(Mob* mob, int arg);                                  // 0x1400c3b30
float ComputePitchAngle(float rawAngle);                                       // 0x140278b00

int BoostDashGetLoopBacId(MobShareStateBoostDash* self);                       // 0x140123e50
int BoostDashIsStopAction(MobShareStateBoostDash* self);                       // 0x140123eb0
void BoostDashUpdateSteering(MobShareStateBoostDash* self);                    // 0x140123f30
void BoostDashApplyMove(MobShareStateBoostDash* self);                         // 0x1401242e0
void BoostDashUpdateTrails(MobShareStateBoostDash* self);                      // 0x1401245e0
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

inline void MobVCallDrainStamina(Mob* mob, float amount) {
    typedef void (__fastcall *Fn)(Mob*, float, Mob*, int, int, int);
    void** vtbl = *reinterpret_cast<void***>(mob);
    reinterpret_cast<Fn>(vtbl[0x278 / 8])(mob, amount, mob, -1, -1, -1);
}

}  // namespace

// 0x140122d90
MobShareStateBoostDash::MobShareStateBoostDash(Mob* mob)
    : MobStateShareBase(mob, MOB_STATE_BOOST_DASH, -1) {
    m_entryBacId2c = -1;
    m_exitState28 = 0;
    _mm_storeu_ps(m_dashDir30, _mm_load_ps(&Eva::EmMathConst::vW.x));
    m_backDashTurn40 = 0;
    m_pad44 = 0;
    m_backDashTimer48 = 0;
    m_homingActive4c = 0;
    m_unk50 = 0;
    m_pitchScale54 = 0.0f;
    m_prevBacId58 = -1;
    m_savedAnimSpeed5c = 0;
    m_unk220 = 0;
    std::memset(m_trailHandles60, 0, sizeof(m_trailHandles60));
}

// 0x140122e10 (deleting dtor)
inline MobShareStateBoostDash::~MobShareStateBoostDash() {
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

// 0x140122f00
void MobShareStateBoostDash::OnExit() {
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
    m_pad44 = 0;
    m_homingActive4c = 0;
    m_unk50 = 0;
    m_pitchScale54 = 0.0f;
    m_prevBacId58 = prevBac;
    m_savedAnimSpeed5c = MobAnimTimeScale12C8(m_mob08);
    m_unk220 = 0;
    std::memset(m_trailHandles60, 0, sizeof(m_trailHandles60));

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        _mm_storeu_ps(m_dashDir30, Eva::EmMathConst::vZero.v);
        return;
    }

    if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
        MobSetPitch(m_mob08, 0.0f, 0);
        MobRevertTransform(m_mob08);
    }

    int startBac;
    if (MobGetGuardMoveMode(m_mob08) == 0xc && CanEnterJumpBlock() == 0) {
        startBac = 0x0a;
    } else if (MobGetGuardMoveMode(m_mob08) == 0xe && (MobFlags58Byte(m_mob08) & 3u) != 0) {
        startBac = 0x1c6;
    } else {
        int cur = GetMobAction()->m_actionIdB8;
        if (cur == 0x2bc || cur == 0x2c6 || cur == 0x2c9 || cur == 0x2cc) {
            startBac = 0x2c1;
        } else {
            startBac = 0x07;
        }
    }

    if (MobPrevStateId(m_mob08) == MOB_STATE_DOWN_RECOVERY && prevBac == 0x56) {
        startBac = BoostDashGetLoopBacId(this);
    }
    BoostDashAuraObj* aura = MobAuraA00(m_mob08);
    if (aura != nullptr && aura->m_active08 == 0) {
        startBac = BoostDashGetLoopBacId(this);
    }
    MobPlayAction(m_mob08, startBac);

    Eva::EmVector tmpInput;
    _mm_storeu_ps(m_dashDir30, MobGetMoveInputDir(&tmpInput, m_mob08)->v);

    Eva::EmVector targetDir = Eva::EmMathConst::vW;
    int hasTarget = 0;
    Mob* lockTarget = nullptr;
    int lockMode = MobLockMode(m_mob08);
    if (lockMode >= 0 && lockMode < 2) {
        lockTarget = MobLockTarget(m_mob08);
    }
    if (MobHasLockOn(reinterpret_cast<uint8_t*>(m_mob08) + 0x400, lockTarget) != 0) {
        hasTarget = 1;
        const Eva::EmVector& p440 =
            *reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<const uint8_t*>(m_mob08) + 0x440);
        const Eva::EmVector& p430 =
            *reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<const uint8_t*>(m_mob08) + 0x430);
        targetDir.v = _mm_sub_ps(p440.v, p430.v);
    }

    uint8_t* sub = reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0;
    if (MobGetSub1FD0A(sub) != nullptr || MobGetSub1FD0B(sub) != nullptr ||
        MobGetSub1FD0C(sub) != nullptr) {
        Eva::EmVector tmpVec;
        if (MobGetSub1FD0A(sub) != nullptr) {
            targetDir = *MobGetSub1FD0VecA(sub, &tmpVec);
            hasTarget = 1;
        }
        if (MobGetSub1FD0B(sub) != nullptr) {
            targetDir = *MobGetSub1FD0VecB(sub, &tmpVec);
            hasTarget = 1;
        }
        if (MobGetSub1FD0C(sub) != nullptr) {
            targetDir = *MobGetSub1FD0VecC(sub, &tmpVec);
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
    BoostDashUpdateTrails(this);

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        int cancelState = CheckCancelTransition();
        if (cancelState != 0) {
            m_exitState28 = cancelState;
            return cancelState;
        }

        if (BoostDashIsStopAction(this) != 0 && GetMobAction()->IsCurrentAnimFinished() != 0) {
            int next = CheckMovementOrIdle(0, 0);
            m_exitState28 = next;
            return next;
        }

        int curBac = GetMobAction()->m_actionIdB8;
        if (curBac == 0x08 || curBac == 0x0b || curBac == 0x1c7) {
            int moveNext = CheckMovementOrIdle(0, 0);
            if (MobGetGuardMoveMode(m_mob08) == 0xb && moveNext == MOB_STATE_GUARD) {
                m_exitState28 = MOB_STATE_GUARD_DASH;
                return MOB_STATE_GUARD_DASH;
            }
        }
    }

    int isModeC = (MobGetGuardMoveMode(m_mob08) == 0xc) ? 1 : 0;

    if (IsMobRemote(m_mob08) == 0 || MobVal273C(m_mob08) != 1) {
        int curBac = GetMobAction()->m_actionIdB8;
        if (curBac == 0x07 || curBac == 0x0a || curBac == 0x1c6 || curBac == 0x2c1) {
            if (IsMobLocal(m_mob08) != 0 && CanEnterBoostDash() == 0 && isModeC == 0) {
                int startBac = GetMobAction()->m_actionIdB8;
                Eva::EmVector dir;
                dir.v = _mm_loadu_ps(m_dashDir30);
                int stepBac = (startBac == 0x2c1) ? 0x2c4 : 0x0e;

                Eva::EmVector targetDir = Eva::EmMathConst::vW;
                int hasTarget = 0;
                Mob* lockTarget = nullptr;
                int lockMode = MobLockMode(m_mob08);
                if (lockMode >= 0 && lockMode < 2) {
                    lockTarget = MobLockTarget(m_mob08);
                }
                if (MobHasLockOn(reinterpret_cast<uint8_t*>(m_mob08) + 0x400, lockTarget) != 0) {
                    hasTarget = 1;
                    const Eva::EmVector& p440 = *reinterpret_cast<const Eva::EmVector*>(
                        reinterpret_cast<const uint8_t*>(m_mob08) + 0x440);
                    const Eva::EmVector& p430 = *reinterpret_cast<const Eva::EmVector*>(
                        reinterpret_cast<const uint8_t*>(m_mob08) + 0x430);
                    targetDir.v = _mm_sub_ps(p440.v, p430.v);
                }

                uint8_t* sub = reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0;
                if (MobGetSub1FD0A(sub) != nullptr || MobGetSub1FD0B(sub) != nullptr ||
                    MobGetSub1FD0C(sub) != nullptr) {
                    Eva::EmVector tmpVec;
                    if (MobGetSub1FD0A(sub) != nullptr) {
                        targetDir = *MobGetSub1FD0VecA(sub, &tmpVec);
                    }
                    if (MobGetSub1FD0B(sub) != nullptr) {
                        targetDir = *MobGetSub1FD0VecB(sub, &tmpVec);
                    }
                    if (MobGetSub1FD0C(sub) != nullptr) {
                        targetDir = *MobGetSub1FD0VecC(sub, &tmpVec);
                    }
                    hasTarget = 1;
                }

                if (hasTarget != 0 && MobGetGuardMoveMode(m_mob08) != 0xb) {
                    int relDir = 0;
                    bool useTargetDir = (IsTargetWithinDistSq(-1.0f) != 0);
                    if (!useTargetDir) {
                        int eb = m_entryBacId2c;
                        if (eb == 0x2c4 || eb == 0x2bc || eb == 0x2c6 || eb == 0x2c7 ||
                            eb == 0x2c9 || eb == 0x2ca || eb == 0x2cc || eb == 0x2cd ||
                            (static_cast<unsigned int>(eb) <= 0x14u &&
                             ((0x1fe003u >> eb) & 1u) != 0)) {
                            useTargetDir = true;
                        } else if (eb == 4) {
                            relDir = 1;
                        } else if (eb == 5) {
                            relDir = 3;
                        } else if (eb == 6) {
                            relDir = 2;
                        } else {
                            for (int k = 0; k < 3; ++k) {
                                if (eb == g_boostDashStepBacTable140f6c660[k * 2] ||
                                    eb == g_boostDashStepBacTable140f6c660[k * 2 + 1]) {
                                    if (k == 0) relDir = 1;
                                    else if (k == 1) relDir = 3;
                                    else if (k == 2) relDir = 2;
                                }
                            }
                        }
                    }

                    if (useTargetDir) {
                        relDir = ClassifyRelativeDir4(
                            reinterpret_cast<const Eva::EmVector*>(m_dashDir30), &targetDir);
                    }

                    if (relDir == 1) {
                        stepBac = (startBac == 0x2c1) ? 0x2c7 : 0x10;
                        dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(-1.0f));
                    } else if (relDir == 2) {
                        Eva::EmMatrix rot = Eva::EmMathConst::mIdentity;
                        rot.m[0][0] = -4.37113883e-8f;
                        rot.m[0][2] = 1.0f;
                        rot.m[2][0] = -1.0f;
                        rot.m[2][2] = -4.37113883e-8f;
                        dir.v = _mm_add_ps(
                            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(dir.x), rot.r[0]),
                                       _mm_mul_ps(_mm_set1_ps(dir.y), rot.r[1])),
                            _mm_mul_ps(_mm_set1_ps(dir.z), rot.r[2]));
                        stepBac = (startBac == 0x2c1) ? 0x2cd : 0x14;
                    } else if (relDir == 3) {
                        Eva::EmMatrix rot = Eva::EmMathConst::mIdentity;
                        rot.m[0][0] = -4.37113883e-8f;
                        rot.m[0][2] = -1.0f;
                        rot.m[2][0] = 1.0f;
                        rot.m[2][2] = -4.37113883e-8f;
                        dir.v = _mm_add_ps(
                            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(dir.x), rot.r[0]),
                                       _mm_mul_ps(_mm_set1_ps(dir.y), rot.r[1])),
                            _mm_mul_ps(_mm_set1_ps(dir.z), rot.r[2]));
                        stepBac = (startBac == 0x2c1) ? 0x2ca : 0x12;
                    }
                }

                MobFlags27C0(m_mob08) |= 0x80u;
                MobSetFaceDir(m_mob08, &dir, 1);
                MobOnDamageAirPostEnter(m_mob08);
                MobPlayAction(m_mob08, stepBac);
                m_backDashTurn40 = 0;
            } else if (GetMobAction()->IsCurrentAnimFinished() != 0) {
                if (isModeC == 0) {
                    MobOnDamageAirPostEnter(m_mob08);
                }
                int loopBac = BoostDashGetLoopBacId(this);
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
        m_backDashTimer48 -= static_cast<int>(static_cast<int64_t>(dt * kFixedFramesPerSec));
    }

    bool triggerStop = false;
    if (MobVCallIsStaminaEmpty(m_mob08) != 0 && m_mob08->Func0CFFE0() == 0) {
        MobApplyStaminaBreak(m_mob08, -1.0f, 1);
        triggerStop = true;
    } else {
        int curBac = GetMobAction()->m_actionIdB8;
        bool isDashLoop = (curBac == 0x08 || curBac == 0x0b || curBac == 0x1c7);
        if (m_mob08->Func0CFFE0() != 0 && isDashLoop) {
            triggerStop = true;
        } else if (IsMobLocal(m_mob08) != 0 && isDashLoop) {
            if (IsStickTilted(0.6f) == 0) {
                triggerStop = true;
            } else if (isModeC != 0) {
                if (MobCheckGroundContact(m_mob08, 0) != 0) {
                    MobRevertTransform(m_mob08);
                } else {
                    MobOnDamageAirPostEnter(m_mob08);
                }
                int loopBac = BoostDashGetLoopBacId(this);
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

    if (triggerStop) {
        if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
            MobSetPitch(m_mob08, 0.0f, 0);
            MobRevertTransform(m_mob08);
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
        int curBac = GetMobAction()->m_actionIdB8;
        if (curBac == 0x08 || curBac == 0x0b || curBac == 0x1c7) {
            MobAuraStart(aura);
            MobVCallDrainStamina(m_mob08, Common::GetFrameRateRatio() * 0.16f);
        } else {
            MobAuraStop(aura);
        }
    }

    BoostDashUpdateSteering(this);
    MobTurnRate1CE0(m_mob08) = (m_homingActive4c != 0) ? 0.5f : GetElapsedTime();

    if (IsMobRemote(m_mob08) == 0 || MobVal273C(m_mob08) != 1) {
        int curBac = GetMobAction()->m_actionIdB8;
        bool isStepCancelBac =
            (curBac == 0x2c4 || curBac == 0x2c7 || curBac == 0x2ca || curBac == 0x2cd ||
             (static_cast<unsigned int>(curBac) <= 0x14u && ((0x154000u >> curBac) & 1u) != 0));
        if (isStepCancelBac && IsTargetWithinDistSq(-1.0f) != 0) {
            FaceTarget(1, 1);
        } else {
            Mob* lockTarget = nullptr;
            int lockMode = MobLockMode(m_mob08);
            if (lockMode >= 0 && lockMode < 2) {
                lockTarget = MobLockTarget(m_mob08);
            }
            uint8_t* sub = reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0;
            bool hasTarget =
                (MobHasLockOn(reinterpret_cast<uint8_t*>(m_mob08) + 0x400, lockTarget) != 0 ||
                 MobGetSub1FD0A(sub) != nullptr || MobGetSub1FD0B(sub) != nullptr ||
                 MobGetSub1FD0C(sub) != nullptr);
            if (!hasTarget) {
                if (IsMobLocal(m_mob08) != 0) {
                    MobSetPitch(m_mob08, 0.0f, 0);
                }
            } else if (m_homingActive4c == 0) {
                MobSetPitch(m_mob08, 0.0f, 0);
            } else {
                Eva::EmVector tmpVec;
                if (MobGetSub1FD0A(sub) != nullptr) MobGetSub1FD0VecA(sub, &tmpVec);
                if (MobGetSub1FD0B(sub) != nullptr) MobGetSub1FD0VecB(sub, &tmpVec);
                if (MobGetSub1FD0C(sub) != nullptr) MobGetSub1FD0VecC(sub, &tmpVec);
                FaceTargetPitchOnly();
                float pitch = ComputePitchAngle(MobRawPitch1CBC(m_mob08)) * m_pitchScale54;
                MobSetPitch(m_mob08, pitch, 0);
            }
        }

        bool skipMove = false;
        if (BoostDashIsStopAction(this) != 0) {
            BoostDashPadDevice* pad = GetCommandPad(MobCommand(m_mob08));
            if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
                skipMove = true;
            }
        }
        if (!skipMove) {
            BoostDashApplyMove(this);
        }
    }

    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
