#include "Game/Battle/MobShareStateGuard.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct GuardPadButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsActive();  // slot 5 (+0x28)
};

struct GuardPadDevice {
    uint8_t m_pad00[0x18];
    GuardPadButton* m_btn18;  // +0x18
    uint8_t m_pad20[0x90];
    GuardPadButton* m_btnB0;  // +0xb0
};

extern "C" {
extern void* g_guardEvent14157f0b8;                                          // 0x14157f0b8
void MobPlayAction(Mob* mob, int bacId);                                     // 0x1400c3be0
void NotifyGuardStart(void* mgr, int mobIndex);                              // 0x140178880
GuardPadDevice* MobGetPadDevice(Mob* mob);                                   // 0x1400c8bc0
int MobCheckJumpAllowed(Mob* mob, int arg);                                  // 0x1400c3b30
int MobGetGuardMoveMode(Mob* mob);                                           // 0x1400c8bb0
int IsMobRemote(Mob* mob);                                                   // 0x1400d02d0
int IsMobLocal(Mob* mob);                                                    // 0x1400d0210
void MobGetDeflectDir(Eva::EmVector* outDir, Mob* mob);                      // 0x14011f340
Eva::EmVector* MobGetWorldPos(Mob* mob, Eva::EmVector* outPos);              // 0x1400c9290
void MobFaceDeflectTarget(Mob* mob, const Eva::EmVector* dir, const Eva::EmVector* pos);  // 0x1400d25b0
}

inline Command* MobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}
inline MobAction* MobActionPtr(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<uint8_t*>(mob) + 0x11d0);
}
inline int MobPrevStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c4);
}
inline int& MobDeflectActive1878(Mob* mob) {
    return *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(mob) + 0x1878);
}
inline int& MobDeflectSeq187C(Mob* mob) {
    return *reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(mob) + 0x187c);
}
inline uint64_t& MobDeflectPair1878(Mob* mob) {
    return *reinterpret_cast<uint64_t*>(reinterpret_cast<uint8_t*>(mob) + 0x1878);
}
inline int MobVal273C(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x273c);
}

}  // namespace

// 0x14012c6a0
void MobShareStateGuard::OnEnter() {
    MobStateShareBase::OnEnter();
    int startId = GetGuardStartBacId();
    int loopId = GetGuardLoopBacId();
    GetGuardEndBacId();

    if (loopId != GetMobAction()->m_actionIdB8) {
        int hasStart = GetMobAction()->HasActionEntry(startId);
        Mob* mob = m_mob08;
        if (hasStart != 0 &&
            MobPrevStateId(mob) != MOB_STATE_GUARD &&
            MobPrevStateId(mob) != MOB_STATE_GUARD_DASH &&
            MobPrevStateId(mob) != MOB_STATE_GUARD_RUN &&
            MobPrevStateId(mob) != MOB_STATE_DAMAGE_GUARD &&
            MobPrevStateId(mob) != MOB_STATE_JUST_GUARD) {
            MobPlayAction(mob, startId);
            NotifyGuardStart(g_guardEvent14157f0b8, m_mob08->GetIndex());
        } else {
            MobPlayAction(mob, loopId);
        }
    }

    m_deflectBaseBacId34 = 0x102;
    m_deflectAltToggle2c = -1;
    m_deflectPhase28 = 0;
    m_lastDeflectSeq30 = MobDeflectSeq187C(m_mob08);
}

// 0x14012c780
int MobShareStateGuard::OnUpdate(float /*dt*/) {
    Command* cmd = MobCommand(m_mob08);
    int startId = GetGuardStartBacId();
    int loopId = GetGuardLoopBacId();
    int endId = GetGuardEndBacId();

    int cancelState = CheckCancelTransition();
    if (cancelState != 0) {
        return cancelState;
    }

    if (CanEnterFall() != 0) {
        GuardPadDevice* pad = MobGetPadDevice(m_mob08);
        if (pad->m_btn18->IsActive() == 0 && pad->m_btnB0->IsActive() == 0 &&
            MobCheckJumpAllowed(m_mob08, 0) == 0) {
            return MOB_STATE_FALL;
        }
    } else if (MobGetGuardMoveMode(m_mob08) == 0xb) {
        if (CanEnterBoostDash() != 0) {
            return MOB_STATE_GUARD_DASH;
        }
        if (IsStickTiltedRun() != 0) {
            return MOB_STATE_GUARD_RUN;
        }
    }

    Mob* mob = m_mob08;
    if (IsMobRemote(mob) == 0 || MobVal273C(mob) != 1) {
        if (MobDeflectActive1878(m_mob08) == 0) {
            m_deflectPhase28 = 0;
        } else {
            Eva::EmVector dir;
            MobGetDeflectDir(&dir, m_mob08);
            int seq = MobDeflectSeq187C(m_mob08);
            if (m_lastDeflectSeq30 != seq) {
                Eva::EmVector tmpPos;
                m_lastDeflectSeq30 = seq;
                Eva::EmVector* pos = MobGetWorldPos(m_mob08, &tmpPos);
                MobFaceDeflectTarget(m_mob08, &dir, pos);
                dir.y = 0.0f;
                const Eva::EmVector& zero = Eva::EmMathConst::vZero;
                if (dir.x == zero.x && dir.y == zero.y && dir.z == zero.z && dir.w == zero.w) {
                    m_deflectBaseBacId34 = 0x102;
                }
                if (m_deflectAltToggle2c != 0) {
                    m_deflectAltToggle2c = 0;
                } else {
                    m_deflectAltToggle2c = 1;
                }
                m_deflectPhase28 = 0;
            }
            switch (m_deflectPhase28) {
                case 0:
                    MobPlayAction(m_mob08, m_deflectBaseBacId34 + m_deflectAltToggle2c);
                    m_deflectPhase28 = 1;
                    break;
                case 1:
                    if (MobActionPtr(m_mob08)->IsCurrentAnimFinished() != 0) {
                        MobDeflectPair1878(m_mob08) = 0;
                        m_deflectBaseBacId34 = 0x102;
                        if (m_deflectAltToggle2c != 0) {
                            m_deflectAltToggle2c = 0;
                        } else {
                            m_deflectAltToggle2c = 1;
                        }
                        m_deflectPhase28 = 0;
                        m_lastDeflectSeq30 = MobDeflectSeq187C(m_mob08);
                    }
                    break;
            }
        }
    }

    if (IsMobLocal(m_mob08) != 0) {
        MobAction* act = GetMobAction();
        int curBac = act->m_actionIdB8;
        if (startId == curBac && act->IsCurrentAnimFinished() != 0) {
            MobPlayAction(m_mob08, loopId);
        } else if (loopId == act->m_actionIdB8) {
            if (cmd->vf09() == 0) {
                MobPlayAction(m_mob08, endId);
            }
        } else if (endId == act->m_actionIdB8 && act->IsCurrentAnimFinished() != 0) {
            int moveNext = CheckMovementOrIdle(0, 0);
            if (moveNext != 0) {
                return moveNext;
            }
        } else {
            GetGuardStartBacId();
            GetGuardLoopBacId();
            GetGuardEndBacId();
            if (static_cast<unsigned int>(curBac - 0x36) > 5u) {
                if (act->IsCurrentAnimFinished() != 0) {
                    if (cmd->vf09() == 0) {
                        MobPlayAction(m_mob08, endId);
                    } else {
                        MobPlayAction(m_mob08, loopId);
                    }
                }
            }
        }
    }

    return 0;
}

// 0x14012ca80
void MobShareStateGuard::ResetDeflectState() {
    m_deflectAltToggle2c = -1;
    m_deflectPhase28 = 0;
    m_lastDeflectSeq30 = 0;
    m_deflectBaseBacId34 = 0x102;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
