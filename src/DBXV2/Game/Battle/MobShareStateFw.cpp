#include "Game/Battle/MobShareStateFw.h"
#include <cmath>
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct FwBody4D8 {
    void SetMotionParam10(float v) {
        typedef void (__fastcall *Fn)(FwBody4D8*, float);
        void** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vtbl[0x10 / 8])(this, v);
    }
    void SetMotionParam18(float v) {
        typedef void (__fastcall *Fn)(FwBody4D8*, float);
        void** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vtbl[0x18 / 8])(this, v);
    }
    void SetMotionParam20(float v, int flag) {
        typedef void (__fastcall *Fn)(FwBody4D8*, float, int);
        void** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vtbl[0x20 / 8])(this, v, flag);
    }
    void SetMotionParam28(float v) {
        typedef void (__fastcall *Fn)(FwBody4D8*, float);
        void** vtbl = *reinterpret_cast<void***>(this);
        reinterpret_cast<Fn>(vtbl[0x28 / 8])(this, v);
    }
};

extern "C" {
extern float g_fwMaxHoverPitch141487c80;        // 0x141487c80 (80 deg = 1.39626336f, 0x3fb2b8c2)
extern float g_fwLandingSlopeThresh141487d78;   // 0x141487d78 (30 deg = 0.52359879f, 0x3f060a92)
extern float g_fwHoverPitchUpThresh141487d7c;   // 0x141487d7c (+20 deg = 0.34906584f, 0x3eb2b8c2)
extern float g_fwHoverPitchDownThresh141487d80; // 0x141487d80 (-20 deg = -0.34906584f, 0xbeb2b8c2)
extern float g_fwHoverPitchDelta141487d84;      // 0x141487d84 (20 deg = 0.34906584f, 0x3eb2b8c2)
extern int g_fwHoverTiltDelay141487d88;         // 0x141487d88 (0x1e0000 = 30 frames in 16.16 fixed)

int MobGetIdleVariant(Mob* mob);                                            // 0x1400c92a0
int IsMobRemote(Mob* mob);                                                  // 0x1400d02d0
void MobPlayAction(Mob* mob, int bacId);                                    // 0x1400c3be0
uint64_t MobGetStatusFlags(Mob* mob);                                       // 0x1400c8b00
void MobSetAirborne(Mob* mob);                                              // 0x1400da800
void MobSetGrounded(Mob* mob);                                              // 0x1400d0ed0
int MobCheckGroundContact(Mob* mob, int arg);                               // 0x1400c3b30
int MobCheckBodyReset(Mob* mob);                                            // 0x1400d0420
int MobStateSelectLandingBac(MobStateShareBase* state, int table, int arg); // 0x14011c230
int MobUpdateTargetTracking(void* track400, Mob* target);                   // 0x14010b2a0
void ComputeVecPitchYaw(const Eva::EmVector* v, float* outYaw, float* outPitch, int flag); // 0x1402792a0
float WrapAngleRad(float angle);                                            // 0x140278b00
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);           // 0x1400d8e90
void MobSetPitch(Mob* mob, float pitch, int flag);                          // 0x1400e7950
}

inline uint32_t MobFlags54(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline uint32_t MobFlags64(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x64);
}
inline uint32_t MobFlags68(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x68);
}
inline uint32_t MobFlags78(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x78);
}
inline int& MobReadyFlag8C(Mob* mob) {
    return *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(mob) + 0x8c);
}
inline FwBody4D8* MobBody4D8(Mob* mob) {
    return *reinterpret_cast<FwBody4D8**>(reinterpret_cast<uint8_t*>(mob) + 0x4d8);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline float MobRoll1CB8(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1cb8);
}
inline float MobPitch1CBC(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1cbc);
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

inline int MobVCallIsBossGuardBroken(Mob* mob) {
    typedef int (__fastcall *Fn)(Mob*);
    void** vtbl = *reinterpret_cast<void***>(mob);
    return reinterpret_cast<Fn>(vtbl[0x1f0 / 8])(mob);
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

}  // namespace

// 0x14012bf00
void MobShareStateFw::OnEnter() {
    MobStateShareBase::OnEnter();
    m_hoverTiltTimer28 = 0;
    m_pendingEndBac2c = -1;
    m_prevFlags68_30 = MobFlags68(m_mob08);
    m_prevIdleVariant34 = MobGetIdleVariant(m_mob08);

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) != 0 && MobVal273C(mob) == 1) {
        return;
    }

    if (static_cast<unsigned int>(MobLockMode(m_mob08)) <= 1u &&
        MobLockTarget(m_mob08) != nullptr) {
        m_hoverTiltTimer28 = g_fwHoverTiltDelay141487d88;
    }

    if ((MobFlags78(m_mob08) & 0x1000u) != 0) {
        MobPlayAction(m_mob08, 0);
        return;
    }

    int bacId = IsAirborne();
    if (bacId != 1 && (MobGetStatusFlags(m_mob08) & 0x10u) != 0) {
        bacId = 1;
        MobSetAirborne(m_mob08);
    }

    int prevState = MobPrevStateId(m_mob08);
    if (prevState == MOB_STATE_GUARD || prevState == MOB_STATE_DAMAGE_GUARD) {
        int guardEnd = GetGuardEndBacId();
        if (guardEnd != GetMobAction()->m_actionIdB8 &&
            GetMobAction()->HasActionEntry(guardEnd) != 0) {
            bacId = guardEnd;
            m_pendingEndBac2c = guardEnd;
        }
    }

    if (bacId == 0) {
        if (GetMobAction()->m_actionIdB8 == 0x45) {
            bacId = 0x46;
            m_pendingEndBac2c = 0x46;
        }
    } else if (bacId == 1) {
        if (GetMobAction()->m_actionIdB8 == 0x48) {
            bacId = 0x49;
            m_pendingEndBac2c = 0x49;
        }
    }

    if (UpdateHoverTilt(0.0f) == 0) {
        if (bacId == 1) {
            float pitch = WrapAngleRad(MobPitch1CBC(m_mob08));
            SelectHoverTiltBac(pitch, &bacId);
        }
        MobPlayAction(m_mob08, bacId);
    }

    FwBody4D8* body = MobBody4D8(m_mob08);
    if (body != nullptr) {
        body->SetMotionParam10(0.0f);
        body->SetMotionParam28(1.0f / 30.0f);
        if (MobCheckBodyReset(m_mob08) != 0) {
            body->SetMotionParam18(0.0f);
            body->SetMotionParam20(0.0f, 0);
        }
    }

    MobReadyFlag8C(m_mob08) = 1;
}

// 0x14012c110
int MobShareStateFw::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }

    if (MobVCallIsBossGuardBroken(m_mob08) != 0) {
        return ((MobFlags54(m_mob08) & 0x30u) != 0) ? MOB_STATE_KUZURE_DOWN : MOB_STATE_FLOAT_DOWN;
    }

    int moveNext = CheckMovementTransition(0, 0, 0);
    if (moveNext != 0) {
        return moveNext;
    }

    if ((MobFlags64(m_mob08) & 1u) != 0) {
        int prevState = MobPrevStateId(m_mob08);
        if (prevState == MOB_STATE_GUARD || prevState == MOB_STATE_DAMAGE_GUARD) {
            int guardEnd = GetGuardEndBacId();
            if (guardEnd != GetMobAction()->m_actionIdB8) {
                return MOB_STATE_SHOOTING_FW;
            }
            MobAction* act = GetMobAction();
            if (guardEnd == act->m_actionIdB8 && act->IsCurrentAnimFinished() != 0) {
                return MOB_STATE_SHOOTING_FW;
            }
        } else {
            return MOB_STATE_SHOOTING_FW;
        }
    }

    if (m_pendingEndBac2c >= 0 && m_pendingEndBac2c == GetMobAction()->m_actionIdB8 &&
        GetMobAction()->IsCurrentAnimFinished() != 0) {
        int idle = IsAirborne();
        MobPlayAction(m_mob08, idle);
        m_pendingEndBac2c = -1;
    } else if ((GetMobAction()->m_actionIdB8 == 0x44 && GetMobAction()->IsCurrentAnimFinished() != 0) ||
               (GetMobAction()->m_actionIdB8 == 0x47 && GetMobAction()->IsCurrentAnimFinished() != 0)) {
        int bac = ((MobFlags54(m_mob08) & 0x30u) != 0) ? 0x48 : 0x45;
        MobPlayAction(m_mob08, bac);
    } else if (GetMobAction()->m_actionIdB8 == 0x45 || GetMobAction()->m_actionIdB8 == 0x48) {
        if ((m_prevFlags68_30 & 4u) != 0 && (MobFlags68(m_mob08) & 4u) == 0) {
            int bac = ((MobFlags54(m_mob08) & 0x30u) != 0) ? 0x49 : 0x46;
            MobPlayAction(m_mob08, bac);
        }
    } else if ((GetMobAction()->m_actionIdB8 == 0x46 && GetMobAction()->IsCurrentAnimFinished() != 0) ||
               (GetMobAction()->m_actionIdB8 == 0x49 && GetMobAction()->IsCurrentAnimFinished() != 0)) {
        int idle = IsAirborne();
        MobPlayAction(m_mob08, idle);
        m_pendingEndBac2c = -1;
    } else if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        int idle = IsAirborne();
        MobPlayAction(m_mob08, idle);
        m_pendingEndBac2c = -1;
    } else if (m_prevIdleVariant34 != MobGetIdleVariant(m_mob08)) {
        m_prevIdleVariant34 = MobGetIdleVariant(m_mob08);
        int idle = IsAirborne();
        MobPlayAction(m_mob08, idle);
        m_pendingEndBac2c = -1;
    }

    if ((MobFlags78(m_mob08) & 0x1000u) != 0) {
        if ((MobFlags54(m_mob08) & 0x30u) != 0) {
            MobSetGrounded(m_mob08);
            MobPlayAction(m_mob08, 0);
        }
    } else {
        uint64_t forceAir = MobGetStatusFlags(m_mob08) & 0x10u;
        uint32_t airBits = MobFlags54(m_mob08) & 0x30u;
        if (forceAir != 0) {
            if (airBits == 0) {
                MobSetAirborne(m_mob08);
                MobPlayAction(m_mob08, 1);
            }
        } else {
            int onGround = MobCheckGroundContact(m_mob08, 0);
            if (airBits != 0) {
                if (onGround != 0) {
                    MobSetGrounded(m_mob08);
                    float absRoll = FastFabs(WrapAngleRad(MobRoll1CB8(m_mob08)));
                    int landBac = 0;
                    if (absRoll > g_fwLandingSlopeThresh141487d78) {
                        landBac = MobStateSelectLandingBac(this, 4, 0);
                    }
                    MobPlayAction(m_mob08, landBac);
                }
            } else {
                if (onGround == 0) {
                    MobSetAirborne(m_mob08);
                    MobPlayAction(m_mob08, 1);
                }
            }
        }
    }

    UpdateHoverTilt(dt);
    return 0;
}

// 0x14012c460
int MobShareStateFw::SelectHoverTiltBac(float pitchRad, int* outBacId) {
    *outBacId = 1;
    if (pitchRad > g_fwHoverPitchUpThresh141487d7c) {
        if (GetMobAction()->HasActionEntry(0xbe) != 0) {
            *outBacId = 0xbe;
        }
        return 1;
    }
    if (pitchRad < g_fwHoverPitchDownThresh141487d80) {
        if (GetMobAction()->HasActionEntry(0xbf) != 0) {
            *outBacId = 0xbf;
        }
        return 1;
    }
    return 0;
}

// 0x14012c4e0
void MobShareStateFw::ResetFwState() {
    m_pendingEndBac2c = -1;
    m_prevFlags68_30 = 0;
    m_prevIdleVariant34 = 0;
}

// 0x14012c4f0
int MobShareStateFw::UpdateHoverTilt(float dt) {
    int lockMode = MobLockMode(m_mob08);
    Mob* target = nullptr;
    if (lockMode < 2 && lockMode >= 0) {
        target = MobLockTarget(m_mob08);
    }

    if (MobUpdateTargetTracking(reinterpret_cast<uint8_t*>(m_mob08) + 0x400, target) == 0) {
        return 0;
    }

    int curBac = GetMobAction()->m_actionIdB8;
    if (curBac != 1 && static_cast<unsigned int>(curBac - 0xbe) > 1u) {
        return 0;
    }

    Eva::EmVector delta;
    __m128 selfPos = _mm_loadu_ps(
        reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(m_mob08) + 0x430));
    __m128 tgtPos = _mm_loadu_ps(
        reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(m_mob08) + 0x440));
    _mm_store_ps(&delta.x, _mm_sub_ps(tgtPos, selfPos));

    float targetPitch = 0.0f;
    ComputeVecPitchYaw(&delta, nullptr, &targetPitch, 0);
    targetPitch = -targetPitch;

    float curPitch = WrapAngleRad(MobPitch1CBC(m_mob08));
    if (targetPitch > 0.0f) {
        if (targetPitch >= g_fwMaxHoverPitch141487c80) {
            targetPitch = g_fwMaxHoverPitch141487c80;
        }
    } else {
        float negMax = -g_fwMaxHoverPitch141487c80;
        if (targetPitch <= negMax) {
            targetPitch = negMax;
        }
    }

    if (FastFabs(targetPitch - curPitch) > g_fwHoverPitchDelta141487d84) {
        m_hoverTiltTimer28 += static_cast<int>(dt * 3932160.0f);
        if (m_hoverTiltTimer28 >= g_fwHoverTiltDelay141487d88) {
            int bacId = 0;
            if (SelectHoverTiltBac(targetPitch, &bacId) != 0) {
                MobPlayAction(m_mob08, bacId);
                m_hoverTiltTimer28 = 0;
                MobSetFaceDir(m_mob08, &delta, 0);
                MobSetPitch(m_mob08, targetPitch, 0);
                return 1;
            }
        }
    }

    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
