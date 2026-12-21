#include "Game/Battle/MobShareStateShootingFw.h"

#include <cmath>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int BAC_IDLE_AIR = 1;
const int BAC_REVIVE_ALLY = 0xda;  // GUESS: name

struct ShootingFwBody {
    void SetMotionParam10(float v) {
        typedef void (__fastcall *Fn)(ShootingFwBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x10 / 8])(this, v);
    }
    void SetMotionParam28(float v) {
        typedef void (__fastcall *Fn)(ShootingFwBody*, float);
        reinterpret_cast<Fn>((*reinterpret_cast<void***>(this))[0x28 / 8])(this, v);
    }
};

// One button of the pad layout at Command+0xd48.
struct ShootingFwPadButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsActive();  // +0x28
};

struct ShootingFwPad {
    std::uint8_t m_pad00[0x18];
    ShootingFwPadButton* m_button18;  // +0x18
    std::uint8_t m_pad20[0x90];
    ShootingFwPadButton* m_buttonB0;  // +0xb0
};

// The battle manager.
struct ShootingFwBattleMgr {
    int IsGbbMode();                          // 0x140086cb0 (xv2p_ProtectIsGbbMode)
    int Func155F70();                         // 0x140155f70
    int IsSameTeam(int index, int other);     // 0x140156480
};

extern "C" {
extern void* g_1415681b8;                  // quest manager
extern ShootingFwBattleMgr* g_1415681c0;   // battle manager
extern float g_fwLandingSlopeThresh141487e08;

int IsGbbMode();                                                 // 0x140086cb0, same function without the manager
void MobClearBadStatus(Mob* mob, int statusId);                  // 0x1400c3b90
int MobCheckGroundContact(Mob* mob, int arg);                    // 0x1400c3b30
void MobPlayAction(Mob* mob, int bacId);                         // 0x1400c3be0
uint64_t MobGetStatusFlags(Mob* mob);                            // 0x1400c8b00
int MobGetGuardMoveMode(Mob* mob);                               // 0x1400c8bb0
ShootingFwPad* MobGetPad(Mob* mob);                              // 0x1400c8bc0
int MobGetIdleVariant(Mob* mob);                                 // 0x1400c92a0
int IsMobRemote(Mob* mob);                                       // 0x1400d02d0
void MobSetGrounded(Mob* mob);                                   // 0x1400d0ed0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);  // 0x1400d8e90
void MobSetAirborne(Mob* mob);                                   // 0x1400da800
float WrapAngleRad(float angle);                                 // 0x140278b00
int sub_14080f310(void* questMgr, int mobIndex);
int sub_140818900(Mob* mob, int arg);
int sub_140818df0(int stage);
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}
inline int MobIsAirborne(Mob* mob) {
    return MobField<uint32_t>(mob, 0x54) & 0x30;
}
inline Mob* LockTarget(Mob* mob) {
    int mode = MobField<int>(mob, 0x2134);
    if (mode >= 2) return nullptr;
    if (mode < 0) return nullptr;
    return MobField<Mob*>(mob, 0x2020);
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

inline bool IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}

}  // namespace

// 0x1401336c0
void MobShareStateShootingFw::OnEnter() {
    MobStateShareBase::OnEnter();
    m_pendingEndBac28 = -1;
    m_prevFlags68_2c = MobField<uint32_t>(m_mob08, 0x68);
    m_skipRise30 = 0;
    m_prevIdleVariant34 = MobGetIdleVariant(m_mob08);
    MobClearBadStatus(m_mob08, 0xe);
    MobClearBadStatus(m_mob08, 0xf);
    MobClearBadStatus(m_mob08, 0x10);
    MobClearBadStatus(m_mob08, 0x11);
    MobClearBadStatus(m_mob08, 0x1f);
    if (IsRemoteControlled(m_mob08)) {
        return;
    }

    int bacId = IsAirborne();
    int curBac = GetMobAction()->m_actionIdB8;
    if ((MobField<uint8_t>(m_mob08, 0xb0) & 0x10) != 0) {
        // Replacement idle actions count as the normal ones.
        if (curBac == MobField<int>(m_mob08, 0xe0)) {
            curBac = 0;
        } else if (curBac == MobField<int>(m_mob08, 0xe4)) {
            curBac = 1;
        }
    }

    int prevState = MobField<int>(m_mob08, 0x15c4);
    if (prevState == MOB_STATE_GUARD || prevState == MOB_STATE_DAMAGE_GUARD) {
        int guardEnd = GetGuardEndBacId();
        if (guardEnd != GetMobAction()->m_actionIdB8 && GetMobAction()->HasActionEntry(guardEnd) != 0) {
            bacId = guardEnd;
            m_pendingEndBac28 = guardEnd;
        }
    }

    if (bacId == 0) {
        if (GetMobAction()->m_actionIdB8 == 0x45) {
            bacId = 0x46;
            m_pendingEndBac28 = 0x46;
        }
    } else if (bacId == 1) {
        if (GetMobAction()->m_actionIdB8 == 0x48) {
            bacId = 0x49;
            m_pendingEndBac28 = 0x49;
        } else {
            float pitch = WrapAngleRad(MobField<float>(m_mob08, 0x1cbc));
            if (pitch > 0.34906584f) {
                if (GetMobAction()->HasActionEntry(0xbe) != 0) {
                    bacId = 0xbe;
                }
            } else if (pitch < -0.34906584f) {
                if (GetMobAction()->HasActionEntry(0xbf) != 0) {
                    bacId = 0xbf;
                }
            }
            MobSetAirborne(m_mob08);
        }
    }
    if (bacId != curBac) {
        MobPlayAction(m_mob08, bacId);
    }

    if (MobField<int>(m_mob08, 0x15c4) != MOB_STATE_FW) {
        ShootingFwBody* body = MobField<ShootingFwBody*>(m_mob08, 0x4d8);
        if (body != nullptr) {
            body->SetMotionParam10(0.0f);
            body->SetMotionParam28(1.0f / 30.0f);
        }
    }
    m_skipRise30 = 1;
    MobField<int>(m_mob08, 0x8c) = 1;
}

// 0x140133910
int MobShareStateShootingFw::OnUpdate(float) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (MobField<int>(m_mob08, 0x1288) == 0xcc) {
        return 0;
    }
    if (m_mob08->vf62() != 0) {
        return MobIsAirborne(m_mob08) != 0 ? MOB_STATE_FLOAT_DOWN : MOB_STATE_KUZURE_DOWN;
    }

    if (m_skipRise30 != 0) {
        if (MobField<int>(m_mob08, 0x15c4) != MOB_STATE_SUITE_HEIGHT || MobIsAirborne(m_mob08) == 0 ||
            MobField<Command*>(m_mob08, 0x4e8)->vf15() == 0) {
            m_skipRise30 = 0;
        }
    }
    int next = CheckMovementTransition(0, 0, m_skipRise30);
    if (next != 0) {
        switch (next) {
        case MOB_STATE_RUN:
            if (MobCheckGroundContact(m_mob08, 0) != 0) {
                MobSetGrounded(m_mob08);
            }
            break;
        case MOB_STATE_RISE: {
            ShootingFwPad* pad = MobGetPad(m_mob08);
            if (pad->m_button18->IsActive() != 0 && pad->m_buttonB0->IsActive() != 0) {
                return 0;
            }
            if (CanEnterJumpPressed() == 0) {
                return 0;
            }
            break;
        }
        case MOB_STATE_FALL: {
            ShootingFwPad* pad = MobGetPad(m_mob08);
            if (pad->m_button18->IsActive() != 0 && pad->m_buttonB0->IsActive() != 0) {
                return 0;
            }
            if (MobCheckGroundContact(m_mob08, 0) != 0) {
                return 0;
            }
            break;
        }
        }
        return next;
    }

    int pending = m_pendingEndBac28;
    if (pending >= 0 && IsActionFinished(GetMobAction(), pending)) {
        MobPlayAction(m_mob08, IsAirborne());
        m_pendingEndBac28 = -1;
    } else if (IsActionFinished(GetMobAction(), 0x44) ||
               IsActionFinished(GetMobAction(), 0x47)) {
        MobPlayAction(m_mob08, MobIsAirborne(m_mob08) != 0 ? 0x48 : 0x45);
    } else if (GetMobAction()->m_actionIdB8 == 0x45 || GetMobAction()->m_actionIdB8 == 0x48) {
        if ((m_prevFlags68_2c & 4u) != 0 && (MobField<uint32_t>(m_mob08, 0x68) & 4u) == 0) {
            MobPlayAction(m_mob08, MobIsAirborne(m_mob08) != 0 ? 0x49 : 0x46);
        }
    } else if (IsActionFinished(GetMobAction(), 0x46) ||
               IsActionFinished(GetMobAction(), 0x49)) {
        MobPlayAction(m_mob08, IsAirborne());
        m_pendingEndBac28 = -1;
    } else if (IsActionFinished(GetMobAction(), 0x38) ||
               IsActionFinished(GetMobAction(), 0x3b)) {
        MobPlayAction(m_mob08, IsAirborne());
        m_pendingEndBac28 = -1;
    } else if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        MobPlayAction(m_mob08, IsAirborne());
        m_pendingEndBac28 = -1;
    } else if (m_prevIdleVariant34 != MobGetIdleVariant(m_mob08)) {
        m_prevIdleVariant34 = MobGetIdleVariant(m_mob08);
        MobPlayAction(m_mob08, IsAirborne());
        m_pendingEndBac28 = -1;
    }

    if (GetMobAction()->m_actionIdB8 == BAC_REVIVE_ALLY) {
        Mob* target = LockTarget(m_mob08);
        if (target != nullptr) {
            Eva::EmVector diff;
            diff.v = _mm_sub_ps(target->GetPos1a70().v, m_mob08->GetPos1a70().v);
            // Retail takes the height from the mob itself, not the difference.
            Eva::EmVector dir;
            dir.x = diff.x;
            dir.z = diff.z;
            dir.w = diff.w;
            dir.y = m_mob08->GetPos1a70().y;
            float length = std::sqrt(dir.y * dir.y + dir.x * dir.x + dir.z * dir.z);
            if (length != 0.0f) {
                dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(1.0f / length));
            }
            MobSetFaceDir(m_mob08, &dir, 1);
        }
        if (MobField<uint32_t>(m_mob08, 0x2134) > 1 || MobField<Mob*>(m_mob08, 0x2020) == nullptr ||
            MobField<Mob*>(m_mob08, 0x2020)->vf62() == 0) {
            return CheckMovementOrIdle(0, 0);
        }
    } else {
        // Next to a downed ally that is locked on: start reviving them.
        ShootingFwBattleMgr* battle = g_1415681c0;
        Mob* target = LockTarget(m_mob08);
        int moveMode = MobGetGuardMoveMode(m_mob08);
        if (moveMode != 0xb && moveMode != 0xc &&
            !(IsGbbMode() != 0 && sub_140818df0(0xd) != 0 && sub_140818900(m_mob08, 0) == 1) &&
            target != nullptr && target->vf62() != 0 &&
            !(battle->IsGbbMode() != 0 && sub_14080f310(g_1415681b8, target->GetIndex()) == 0) &&
            !(battle->IsGbbMode() != 0 && battle->Func155F70() != 0) &&
            battle->IsSameTeam(m_mob08->GetIndex(), target->GetIndex()) != 0) {
            Eva::EmVector diff;
            diff.v = _mm_sub_ps(m_mob08->GetPos1a70().v, target->GetPos1a70().v);
            float distSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
            if (distSq <= MobField<float>(target, 0x1a4)) {
                MobPlayAction(m_mob08, BAC_REVIVE_ALLY);
            }
        }
    }

    if ((MobField<uint32_t>(m_mob08, 0x78) & 0x1000u) != 0) {
        if (MobIsAirborne(m_mob08) != 0) {
            MobSetGrounded(m_mob08);
            MobPlayAction(m_mob08, 0);
        }
    } else {
        uint64_t forceAir = MobGetStatusFlags(m_mob08) & 0x10u;
        int airborne = MobIsAirborne(m_mob08);
        if (forceAir != 0) {
            if (airborne == 0) {
                MobSetAirborne(m_mob08);
                MobPlayAction(m_mob08, BAC_IDLE_AIR);
            }
        } else {
            int onGround = MobCheckGroundContact(m_mob08, 0);
            if (airborne != 0) {
                if (onGround != 0) {
                    MobSetGrounded(m_mob08);
                    if (FastFabs(WrapAngleRad(MobField<float>(m_mob08, 0x1cb8))) > g_fwLandingSlopeThresh141487e08) {
                        MobPlayAction(m_mob08, GetActionTableId(4, 0));
                    } else {
                        MobPlayAction(m_mob08, 0);
                    }
                }
            } else {
                if (onGround == 0) {
                    MobSetAirborne(m_mob08);
                    MobPlayAction(m_mob08, BAC_IDLE_AIR);
                }
            }
        }
    }
    return 0;
}

// 0x140133fa0, shared with MobShareStateStageReturningRecovery.
void MobShareStateShootingFw::Reset() {
    m_pendingEndBac28 = 0;
    m_prevFlags68_2c = 0;
    m_skipRise30 = 0;
    m_prevIdleVariant34 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
