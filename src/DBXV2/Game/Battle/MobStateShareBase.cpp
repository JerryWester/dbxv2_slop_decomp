#include "Game/Battle/MobStateShareBase.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobShareStateBlowDown.h"
#include "Game/Battle/MobShareStateBoostDash.h"
#include "Game/Battle/MobShareStateBound.h"
#include "Game/Battle/MobShareStateDownRecovery.h"
#include "Game/Battle/MobShareStateDamage.h"
#include "Game/Battle/MobShareStateDamageAir.h"
#include "Game/Battle/MobShareStateDamageGuard.h"
#include "Game/Battle/MobShareStateDodge.h"
#include "Game/Battle/MobShareStateDown.h"
#include "Game/Battle/MobShareStateFall.h"
#include "Game/Battle/MobShareStateFw.h"
#include "Game/Battle/MobShareStateGuard.h"
#include "Game/Battle/MobShareStateGuardBreak.h"
#include "Game/Battle/MobShareStateJump.h"
#include "Game/Battle/MobShareStateJustGuard.h"
#include "Game/Battle/MobShareStateRise.h"
#include "Game/Battle/MobShareStateRun.h"
#include "Game/Battle/MobShareStateSkill.h"
#include "Game/Battle/MobShareStateStep.h"
#include "Game/Battle/MobShareStateStun.h"
#include "Game/Battle/MobShareStateSway.h"
#include "Game/Battle/MobShareStateWakeup.h"
#include "Game/Battle/MobShareStateSquashDown.h"
#include "Game/Battle/MobShareStateSpinDown.h"
#include "Game/Battle/MobShareStateWallDown.h"
#include "Game/Battle/MobShareStateFloatDown.h"
#include "Game/Battle/MobShareStateRecovery.h"
#include "Game/Battle/MobShareStateGuardRun.h"
#include "Game/Battle/MobShareStateGuardDash.h"
#include "Game/Battle/MobShareStateLargeShotDamage.h"
#include "Game/Battle/MobShareStateShockDamage.h"
#include "Game/Battle/MobShareStateYorokeDamage.h"
#include "Game/Battle/MobShareStateKuzureDown.h"
#include "Game/Battle/MobShareStateStopDamage.h"
#include "Game/Battle/MobShareStateParalysisDamage.h"
#include "Game/Battle/MobShareStateSleepDamage.h"
#include "Game/Battle/MobShareStateTimeStopDamage.h"
#include "Game/Battle/MobShareStateDead.h"
#include "Game/Battle/MobShareStateRebirth.h"
#include "Game/Battle/MobShareStateTaiyou.h"
#include "Game/Battle/MobShareStateUseItem.h"
#include "Game/Battle/MobShareStateUseItemZenoh.h"
#include "Game/Battle/MobShareStateSuiteHeight.h"
#include "Game/Battle/MobShareStateShootingFw.h"
#include "Game/Battle/MobShareStateLockSkill.h"
#include "Game/Battle/MobShareStateSwaySkill.h"
#include "Game/Battle/MobShareStateSwayGKS.h"
#include "Game/Battle/MobShareStateSwayFOK.h"
#include "Game/Battle/MobShareStateSwayAvater.h"
#include "Game/Battle/MobShareStateInvincibleSway.h"
#include "Game/Battle/MobShareStateProvocation.h"
#include "Game/Battle/MobSharedStateFlashRevive.h"
#include "Game/Battle/MobSharedStateOverlimit.h"
#include "Game/Battle/MobShareStateCmnReaction.h"
#include "Game/Battle/MobShareStateReceive.h"
#include "Game/Battle/MobShareStateWaitSsp.h"
#include "Game/Battle/MobShareStateEvent.h"
#include "Game/Battle/MobShareStateHirameki.h"
#include "Game/Battle/MobShareStateHypno.h"
#include "Game/Battle/MobShareStateHypnoPrev.h"
#include "Game/Battle/MobShareStateHypnoRecovery.h"
#include "Game/Battle/MobShareStatePlayerRaidHypno.h"
#include "Game/Battle/MobShareStatePlayerRaidHypnoRecovery.h"
#include "Game/Battle/MobShareStateDokabaki.h"
#include "Game/Battle/MobShareStateStageReturningPrepare.h"
#include "Game/Battle/MobShareStateStageReturningRecovery.h"
#include "Game/Battle/MobShareStateExSkillDm2Warp.h"
#include "Game/Battle/MobShareStateExSkillDm2Brg.h"
#include "Game/Battle/MobShareStateExSkillDm2Bbl.h"
#include "Game/Battle/MobShareStateCombiActivation.h"
#include "Game/Battle/MobShareStateCombiStarter.h"
#include "Game/Battle/MobShareStateUltComb.h"
#include "Game/Battle/MobShareStateUltCombKurai.h"
#include "Game/Battle/MobShareStates.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Minimal virtual interfaces referenced by MobStateShareBase.
struct StatePadButton {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsActive();  // slot 5 (+0x28)
};

struct StatePadDevice {
    uint8_t m_pad00[0x18];
    StatePadButton* m_btn18;  // +0x18
    uint8_t m_pad20[0x88];
    StatePadButton* m_btnA8;  // +0xa8
};

struct StateActionMapper {
    virtual void vf00();
    virtual void vf01();
    virtual IMobState* CreateState(Mob* mob, int stateId);  // slot 2 (+0x10)
    virtual int CheckStateOverride(Mob* mob, int checkCurrent, int allowHeld);  // slot 3 (+0x18)
    virtual void vf04();
    virtual void vf05();
    virtual int ResolveBacId(Mob* mob, int bacId);  // slot 6 (+0x30)
};

struct StateBattleManager {
    int IsSameTeam(int mobSlotA, int mobSlotB);  // sub_140156480
    int CheckGbbBlock();                         // sub_140155f70
    int GetTeamIndex(int mobSlot);               // sub_140155020

    uint8_t m_pad00[0x4ef0];
    uint8_t m_overlimit4ef0[1];                  // +0x4ef0
};

struct StateOverlimitMgr {
    int CanUse1(int mobSlot, int teamIdx);       // sub_14016e680
    int CanUse2(Mob* mob);                       // sub_14016e020
    int CanUse3(Mob* mob);                       // sub_14016e5d0
};

struct StateGbbManager {
    int CanRevive(int targetSlot);               // sub_14080f310
};

struct StateNetManager {
    int IsOnline();                              // sub_1401fda40
};

extern "C" {
extern StateBattleManager* g_stateBattleMgr;  // 0x1415681c0
extern StateGbbManager* g_stateGbbMgr;        // 0x1415681b8
extern StateNetManager* g_stateNetMgr;        // 0x14157f0b0

int IsGbbMode_140086CB0();                                      // xv2p_ProtectIsGbbMode
StateActionMapper* MobGetActionMapper(Mob* mob);                // sub_1400c8a70
unsigned int MobGetFlagsC8B00(Mob* mob);                        // sub_1400c8b00
int MobCheckJumpAllowed(Mob* mob, int arg);                     // sub_1400c3b30
int MobCheckAltCancel(Mob* mob);                                // sub_1402793e0
Eva::EmVector* MobGetCenterPos(Mob* mob, Eva::EmVector* out);    // sub_1400c96a0
int MobCheckHeight(Mob* mob, float minHeight);                  // sub_1400d0030
int MobIsDeadOrInvalid(Mob* mob);                               // sub_1400d02c0
int MobHasLockOn(void* lockComp400, Mob* target);               // sub_14010b2a0
void* MobGetSub1FD0A(void* sub1fd0);                            // sub_14010f260
void* MobGetSub1FD0B(void* sub1fd0);                            // sub_14010f310
void* MobGetSub1FD0C(void* sub1fd0);                            // shared_vfunc_14010F420
Eva::EmVector* MobGetSub1FD0VecA(void* sub1fd0, Eva::EmVector* out); // sub_14010e760
Eva::EmVector* MobGetSub1FD0VecB(void* sub1fd0, Eva::EmVector* out); // sub_14010ec60
Eva::EmVector* MobGetSub1FD0VecC(void* sub1fd0, Eva::EmVector* out); // sub_14010ed60
Eva::EmVector* MobGetSub1FD0Pos(void* sub1fd0, Eva::EmVector* out);  // sub_14010eef0
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);    // sub_1400d8e90
void MobSetPitch(Mob* mob, float pitch, int flag);                   // sub_1400e7950
void DirToAngles(const Eva::EmVector* dir, float* outYaw, float* outPitch, float* outRoll); // sub_1402792a0
}

// Inline raw-offset accessors on Mob (keeps Mob.h untouched to avoid regressions).
inline uint32_t MobFlags54(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x54);
}
inline uint32_t MobFlags58(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x58);
}
inline uint32_t MobFlags5C(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x5c);
}
inline uint32_t MobFlags64(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x64);
}
inline uint32_t MobFlags78(const Mob* mob) {
    return *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(mob) + 0x78);
}
inline float MobCurHp(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x100);
}
inline float MobMaxHp(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x104);
}
inline Command* MobCommand(Mob* mob) {
    return *reinterpret_cast<Command**>(reinterpret_cast<uint8_t*>(mob) + 0x4e8);
}
inline MobAction* MobActionPtr(Mob* mob) {
    return reinterpret_cast<MobAction*>(reinterpret_cast<uint8_t*>(mob) + 0x11d0);
}
inline int MobCurBacId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x1288);
}
inline int MobCurStateId(const Mob* mob) {
    return *reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(mob) + 0x15c0);
}
inline float MobCooldown1E3C(const Mob* mob) {
    return *reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(mob) + 0x1e3c);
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
inline StatePadDevice* GetCommandPad(Command* cmd) {
    return *reinterpret_cast<StatePadDevice**>(reinterpret_cast<uint8_t*>(cmd) + 0xd48);
}

inline Mob* GetValidLockTarget(Mob* mob) {
    int mode = MobLockMode(mob);
    if (mode >= 2 || mode < 0) {
        return nullptr;
    }
    return MobLockTarget(mob);
}

__forceinline int HasAnyLockTarget(Mob* mob) {
    Mob* target = GetValidLockTarget(mob);
    if (MobHasLockOn(reinterpret_cast<uint8_t*>(mob) + 0x400, target) != 0) {
        return 1;
    }
    uint8_t* sub = reinterpret_cast<uint8_t*>(mob) + 0x1fd0;
    if (MobGetSub1FD0A(sub) != nullptr || MobGetSub1FD0B(sub) != nullptr || MobGetSub1FD0C(sub) != nullptr) {
        return 1;
    }
    return 0;
}

inline Eva::EmVector Normalize3(Eva::EmVector v) {
    float len = _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(v.x * v.x + v.y * v.y + v.z * v.z)));
    if (len != 0.0f) {
        float inv = 1.0f / len;
        v.v = _mm_mul_ps(v.v, _mm_set1_ps(inv));
    }
    return v;
}

inline int IsMobInAir(const Mob* mob) { return (MobFlags54(mob) & 0x30) != 0; }
inline Eva::EmVector JumpStep(const Eva::EmVector& v, const Eva::EmVector& a, float scale, float t) {
    Eva::EmVector r;
    __m128 tt = _mm_set1_ps(t);
    __m128 half = _mm_mul_ps(tt, _mm_mul_ps(tt, _mm_mul_ps(_mm_set1_ps(0.5f), a.v)));
    r.v = _mm_add_ps(_mm_mul_ps(tt, _mm_mul_ps(_mm_set1_ps(scale), v.v)), half);
    return r;
}
inline void AddJumpStep(Eva::EmVector* p, const Eva::EmVector& v, const Eva::EmVector& a, float scale, float t) {
    __m128 tt = _mm_set1_ps(t);
    p->v = _mm_add_ps(p->v, _mm_add_ps(_mm_mul_ps(tt, _mm_mul_ps(_mm_set1_ps(scale), v.v)),
                                       _mm_mul_ps(tt, _mm_mul_ps(tt, _mm_mul_ps(_mm_set1_ps(0.5f), a.v)))));
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline Eva::EmVector Scale(const Eva::EmVector& v, float s) {
    Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}

}  // namespace

// 0x1401184f0
MobStateShareBase::MobStateShareBase(Mob* mob, int stateId, int flags)
    : IMobState(mob, stateId), m_stateFlags20(flags), m_jumpHoldLatch24(0) {}

// 0x140118640
int MobStateShareBase::CanEnterBoostDash() {
    Command* cmd = MobCommand(m_mob08);
    if (cmd == nullptr) {
        return 0;
    }
    StatePadDevice* pad = GetCommandPad(cmd);
    if (pad != nullptr && pad->m_btn18->IsActive() != 0) {
        return 0;
    }
    if (m_mob08->Func0CFFE0() != 0) {
        return 0;
    }
    Mob* mob = m_mob08;
    if ((MobFlags54(mob) & 0x30u) != 0 && (MobFlags78(mob) & 0x1000u) != 0) {
        return 0;
    }
    if ((MobFlags78(mob) & 0x8000u) != 0) {
        return 0;
    }
    if (cmd->vf20() == 0) {
        return 0;
    }
    if (MobCommand(m_mob08)->vf29(0.6f) == 0) {
        return 0;
    }
    return 1;
}

// 0x140118700
int MobStateShareBase::CanEnterAction() {
    if (m_mob08->vf62() != 0) {
        return 0;
    }
    if (MobCooldown1E3C(m_mob08) > 0.0f) {
        return 0;
    }
    if (MobCommand(m_mob08)->vf21() == 0) {
        return 0;
    }
    if (m_mob08->Func0CFFE0() != 0) {
        return 0;
    }
    return 1;
}

// 0x140118760
int MobStateShareBase::CanEnterFall() {
    Mob* mob = m_mob08;
    if ((MobFlags54(mob) & 0x30u) == 0 || (MobFlags78(mob) & 0x1000u) != 0) {
        return 0;
    }
    StatePadDevice* pad = GetCommandPad(MobCommand(mob));
    if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
        return 0;
    }
    if (MobCommand(m_mob08)->vf16() == 0) {
        return 0;
    }
    return 1;
}

// 0x1401187f0
int MobStateShareBase::CanEnterFlashRevive() {
    Mob* mob = m_mob08;
    if (static_cast<unsigned int>(MobLockMode(mob)) > 1u) {
        return 0;
    }
    Mob* target = MobLockTarget(mob);
    if (target == nullptr) {
        return 0;
    }
    if (g_stateBattleMgr->IsSameTeam(mob->GetIndex(), target->GetIndex()) == 0) {
        return 0;
    }
    if (m_mob08->vf62() != 0) {
        return 0;
    }
    if (target->vf62() == 0) {
        return 0;
    }
    if (g_stateNetMgr->IsOnline() != 0) {
        if (target->IsRemote() != 0 && (MobFlags5C(target) & 0x400000u) != 0) {
            return 0;
        }
        if (MobIsDeadOrInvalid(target) != 0) {
            return 0;
        }
    } else {
        if (MobIsDeadOrInvalid(target) != 0) {
            return 0;
        }
    }
    if (IsGbbMode_140086CB0() != 0) {
        if (g_stateGbbMgr != nullptr && g_stateGbbMgr->CanRevive(target->GetIndex()) == 0) {
            return 0;
        }
        if (g_stateBattleMgr != nullptr && g_stateBattleMgr->CheckGbbBlock() != 0) {
            return 0;
        }
    }
    int grp = m_mob08->GetGroup();
    if (grp == 0xb || grp == 0xc) {
        return 0;
    }
    Mob* self = m_mob08;
    float maxHp = MobMaxHp(self);
    if (maxHp <= 0.0f) {
        return 0;
    }
    if (MobCurHp(self) / maxHp < 0.31f) {
        return 0;
    }
    if (MobCommand(self)->vf23() == 0) {
        return 0;
    }
    return 1;
}

// 0x140118940
int MobStateShareBase::CanEnterGuard() {
    Mob* mob = m_mob08;
    Command* cmd = MobCommand(mob);
    int bacId = GetGuardStartBacId();
    if (MobActionPtr(mob)->HasActionEntry(bacId) == 0) {
        return 0;
    }
    if (m_mob08->Func0CFFE0() != 0) {
        return 0;
    }
    if ((MobFlags58(m_mob08) & 0x200u) != 0) {
        return 0;
    }
    switch (m_mob08->GetControlKind()) {
    case 1:
    case 3: {
        MobStatusHook* hook = m_mob08->GetStatusHook();
        if (hook != nullptr && hook->m_state78 == 4) {
            return 0;
        }
        break;
    }
    default:
        break;
    }
    if (cmd->vf09() == 0) {
        return 0;
    }
    return 1;
}

// 0x1401189f0
int MobStateShareBase::CanEnterJumpHeld() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x4000u) != 0) {
        return 0;
    }
    StatePadDevice* pad = GetCommandPad(MobCommand(mob));
    if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
        return 0;
    }
    switch (m_mob08->GetControlKind()) {
    case 1:
    case 3: {
        MobStatusHook* hook = m_mob08->GetStatusHook();
        if (hook != nullptr) {
            int st = hook->m_state78;
            if (st == 0x62 || st == 5 || st == 0xb) {
                return 0;
            }
        }
        break;
    }
    default:
        break;
    }
    if (MobCommand(m_mob08)->vf15() == 0) {
        return 0;
    }
    return 1;
}

// 0x140118ab0
int MobStateShareBase::CanEnterJumpPressed() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x4000u) != 0) {
        return 0;
    }
    StatePadDevice* pad = GetCommandPad(MobCommand(mob));
    if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
        return 0;
    }
    switch (m_mob08->GetControlKind()) {
    case 1:
    case 3: {
        MobStatusHook* hook = m_mob08->GetStatusHook();
        if (hook != nullptr) {
            int st = hook->m_state78;
            if (st == 0x62 || st == 5 || st == 0xb) {
                return 0;
            }
        }
        break;
    }
    default:
        break;
    }
    if (MobCommand(m_mob08)->vf14() == 0) {
        return 0;
    }
    return 1;
}

// 0x140118b70
int MobStateShareBase::IsStickTilted(float threshold) {
    return MobCommand(m_mob08)->vf29(threshold);
}

// 0x140118b90
int MobStateShareBase::CanEnterOverlimit() {
    StateBattleManager* mgr = g_stateBattleMgr;
    StateOverlimitMgr* ol = reinterpret_cast<StateOverlimitMgr*>(mgr->m_overlimit4ef0);
    int mobIdx = m_mob08->GetIndex();
    int teamIdx = mgr->GetTeamIndex(mobIdx);
    if (ol->CanUse1(mobIdx, teamIdx) == 0) {
        return 0;
    }
    if (ol->CanUse2(m_mob08) == 0) {
        return 0;
    }
    if (ol->CanUse3(m_mob08) == 0) {
        return 0;
    }
    return 1;
}

// 0x140118c20
int MobStateShareBase::IsStickTiltedRun() {
    return MobCommand(m_mob08)->vf29(0.6f);
}

// 0x140118f20
IMobState* MobStateShareBase::Create(int stateId, Mob* mob) {
    IMobState* state = MobGetActionMapper(mob)->CreateState(mob, stateId);
    if (state != nullptr) {
        return state;
    }
    switch (stateId) {
    case MOB_STATE_NULL:
        return XG_NEW MobStateNull(mob);
    case MOB_STATE_FW:
        return XG_NEW MobShareStateFw(mob);
    case MOB_STATE_RUN:
        return XG_NEW MobShareStateRun(mob);
    case MOB_STATE_STEP:
        return XG_NEW MobShareStateStep(mob);
    case MOB_STATE_JUMP:
        return XG_NEW MobShareStateJump(mob);
    case MOB_STATE_RISE:
        return XG_NEW MobShareStateRise(mob);
    case MOB_STATE_FALL:
        return XG_NEW MobShareStateFall(mob);
    case MOB_STATE_SUITE_HEIGHT:
        return XG_NEW MobShareStateSuiteHeight(mob);
    case MOB_STATE_BOOST_DASH:
        return XG_NEW MobShareStateBoostDash(mob);
    case MOB_STATE_GUARD:
        return XG_NEW MobShareStateGuard(mob);
    case MOB_STATE_DODGE:
        return XG_NEW MobShareStateDodge(mob);
    case MOB_STATE_GUARD_DASH:
        return XG_NEW MobShareStateGuardDash(mob);
    case MOB_STATE_GUARD_RUN:
        return XG_NEW MobShareStateGuardRun(mob);
    case MOB_STATE_SHOOTING_FW:
        return XG_NEW MobShareStateShootingFw(mob);
    case MOB_STATE_BOUND:
        return XG_NEW MobShareStateBound(mob);
    case MOB_STATE_DOWN:
        return XG_NEW MobShareStateDown(mob);
    case MOB_STATE_WAKEUP:
        return XG_NEW MobShareStateWakeup(mob);
    case MOB_STATE_DOWN_RECOVERY:
        return XG_NEW MobShareStateDownRecovery(mob);
    case MOB_STATE_SKILL:
        return XG_NEW MobShareStateSkill(mob);
    case MOB_STATE_DAMAGE:
        return XG_NEW MobShareStateDamage(mob);
    case MOB_STATE_DAMAGE_AIR:
        return XG_NEW MobShareStateDamageAir(mob);
    case MOB_STATE_DAMAGE_GUARD:
        return XG_NEW MobShareStateDamageGuard(mob);
    case MOB_STATE_GUARD_BREAK:
        return XG_NEW MobShareStateGuardBreak(mob);
    case MOB_STATE_YOROKE_DAMAGE:
        return XG_NEW MobShareStateYorokeDamage(mob);
    case MOB_STATE_LARGE_SHOT_DAMAGE:
        return XG_NEW MobShareStateLargeShotDamage(mob);
    case MOB_STATE_FLOAT_DOWN:
        return XG_NEW MobShareStateFloatDown(mob);
    case MOB_STATE_BLOW_DOWN:
        return XG_NEW MobShareStateBlowDown(mob);
    case MOB_STATE_SPIN_DOWN:
        return XG_NEW MobShareStateSpinDown(mob);
    case MOB_STATE_WALL_DOWN:
        return XG_NEW MobShareStateWallDown(mob);
    case MOB_STATE_KUZURE_DOWN:
        return XG_NEW MobShareStateKuzureDown(mob);
    case MOB_STATE_SQUASH_DOWN:
        return XG_NEW MobShareStateSquashDown(mob);
    case MOB_STATE_STUN:
        return XG_NEW MobShareStateStun(mob);
    case MOB_STATE_TAIYOU:
        return XG_NEW MobShareStateTaiyou(mob);
    case MOB_STATE_SHOCK_DAMAGE:
        return XG_NEW MobShareStateShockDamage(mob);
    case MOB_STATE_SLEEP_DAMAGE:
        return XG_NEW MobShareStateSleepDamage(mob);
    case MOB_STATE_PARALYSIS_DAMAGE:
        return XG_NEW MobShareStateParalysisDamage(mob);
    case MOB_STATE_STOP_DAMAGE:
        return XG_NEW MobShareStateStopDamage(mob);
    case MOB_STATE_TIME_STOP_DAMAGE:
        return XG_NEW MobShareStateTimeStopDamage(mob);
    case MOB_STATE_TIME_STOP_DAMAGE_RELEASE:
        return XG_NEW MobShareStateTimeStopDamageRelease(mob);
    case MOB_STATE_CMN_REACTION:
        return XG_NEW MobShareStateCmnReaction(mob);
    case MOB_STATE_PROVOCATION:
        return XG_NEW MobShareStateProvocation(mob);
    case MOB_STATE_RECEIVE:
        return XG_NEW MobShareStateReceive(mob);
    case MOB_STATE_SWAY:
        return XG_NEW MobShareStateSway(mob);
    case MOB_STATE_SWAY_SKILL:
        return XG_NEW MobShareStateSwaySkill(mob);
    case MOB_STATE_SWAY_GKS:
        return XG_NEW MobShareStateSwayGKS(mob);
    case MOB_STATE_SWAY_FOK:
        return XG_NEW MobShareStateSwayFOK(mob);
    case MOB_STATE_SWAY_AVATER:
        return XG_NEW MobShareStateSwayAvater(mob);
    case MOB_STATE_INVINCIBLE_SWAY:
        return XG_NEW MobShareStateInvincibleSway(mob);
    case MOB_STATE_HYPNO_PREV:
        return XG_NEW MobShareStateHypnoPrev(mob);
    case MOB_STATE_HYPNO:
        return XG_NEW MobShareStateHypno(mob);
    case MOB_STATE_HYPNO_RECOVERY:
        return XG_NEW MobShareStateHypnoRecovery(mob);
    case MOB_STATE_PLAYER_RAID_HYPNO:
        return XG_NEW MobShareStatePlayerRaidHypno(mob);
    case MOB_STATE_PLAYER_RAID_HYPNO_RECOVERY:
        return XG_NEW MobShareStatePlayerRaidHypnoRecovery(mob);
    case MOB_STATE_LOCK_SKILL:
        return XG_NEW MobShareStateLockSkill(mob);
    case MOB_STATE_LOCK_SKILL_DAMAGE:
        return XG_NEW MobShareStateLockSkillDamage(mob);
    case MOB_STATE_WAIT_SSP:
        return XG_NEW MobShareStateWaitSsp(mob);
    case MOB_STATE_TAG_JOIN:
        return XG_NEW MobShareStateTagJoin(mob);
    case MOB_STATE_ULT_COMB:
        return XG_NEW MobShareStateUltComb(mob);
    case MOB_STATE_ULT_COMB_KURAI:
        return XG_NEW MobShareStateUltCombKurai(mob);
    case MOB_STATE_HIRAMEKI:
        return XG_NEW MobShareStateHirameki(mob);
    case MOB_STATE_EVENT:
        return XG_NEW MobShareStateEvent(mob);
    case MOB_STATE_REBIRTH:
        return XG_NEW MobShareStateRebirth(mob);
    case MOB_STATE_DEAD:
        return XG_NEW MobShareStateDead(mob);
    case MOB_STATE_RECOVERY:
        return XG_NEW MobShareStateRecovery(mob);
    case MOB_STATE_JUST_GUARD:
        return XG_NEW MobShareStateJustGuard(mob);
    case MOB_STATE_JUST_GUARD_DAMAGE:
        return XG_NEW MobShareStateJustGuardDamage(mob);
    case MOB_STATE_DOKABAKI:
        return XG_NEW MobShareStateDokabaki(mob);
    case MOB_STATE_USE_ITEM:
        return XG_NEW MobShareStateUseItem(mob);
    case MOB_STATE_USE_ITEM_ZENOH:
        return XG_NEW MobShareStateUseItemZenoh(mob);
    case MOB_STATE_EX_SKILL_DM2_BRG:
        return XG_NEW MobShareStateExSkillDm2Brg(mob);
    case MOB_STATE_EX_SKILL_DM2_BBL:
        return XG_NEW MobShareStateExSkillDm2Bbl(mob);
    case MOB_STATE_EX_SKILL_DM2_WARP:
        return XG_NEW MobShareStateExSkillDm2Warp(mob);
    case MOB_STATE_COMBI_STARTER_WAIT:
        return XG_NEW MobShareStateCombiStarterWait(mob);
    case MOB_STATE_COMBI_STARTER_DAMAGE:
        return XG_NEW MobShareStateCombiStarterDamage(mob);
    case MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING:
        return XG_NEW MobShareStateCombiActivationOwnerWaiting(mob);
    case MOB_STATE_COMBI_ACTIVATION_OWNER:
        return XG_NEW MobShareStateCombiActivationOwner(mob);
    case MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING:
        return XG_NEW MobShareStateCombiActivationPartnerWaiting(mob);
    case MOB_STATE_COMBI_ACTIVATION_PARTNER:
        return XG_NEW MobShareStateCombiActivationPartner(mob);
    case MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO:
        return XG_NEW MobShareStateCombiActivationTargetMoveTo(mob);
    case MOB_STATE_COMBI_ACTIVATION_TARGET:
        return XG_NEW MobShareStateCombiActivationTarget(mob);
    case MOB_STATE_COMBI_ACTIVATION_BYSTANDER:
        return XG_NEW MobShareStateCombiActivationBystander(mob);
    case MOB_STATE_OVERLIMIT:
        return XG_NEW MobSharedStateOverlimit(mob);
    case MOB_STATE_FLASH_REVIVE:
        return XG_NEW MobSharedStateFlashRevive(mob);
    case MOB_STATE_STAGE_RETURNING_PREPARE:
        return XG_NEW MobShareStateStageReturningPrepare(mob);
    case MOB_STATE_STAGE_RETURNING_RECOVERY:
        return XG_NEW MobShareStateStageReturningRecovery(mob);
    }
    return XG_NEW MobStateNull(mob);
}

// 0x14011af20
MobAction* MobStateShareBase::GetMobAction() {
    return MobActionPtr(m_mob08);
}

// 0x14011af30
int MobStateShareBase::IsAirborne() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x1000u) != 0) {
        return 0;
    }
    return (MobFlags54(mob) & 0x30u) != 0;
}

// 0x14011af50
int MobStateShareBase::GetGuardEndBacId() {
    Mob* mob = m_mob08;
    int bacId = 0x38;
    if ((MobFlags78(mob) & 0x1000u) == 0 && (MobFlags54(mob) & 0x30u) != 0) {
        bacId = 0x3b;
    }
    return MobGetActionMapper(mob)->ResolveBacId(m_mob08, bacId);
}

// 0x14011afa0
int MobStateShareBase::GetGuardLoopBacId() {
    Mob* mob = m_mob08;
    int bacId = 0x37;
    if ((MobFlags78(mob) & 0x1000u) == 0 && (MobFlags54(mob) & 0x30u) != 0) {
        bacId = 0x3a;
    }
    return MobGetActionMapper(mob)->ResolveBacId(m_mob08, bacId);
}

// 0x14011aff0
int MobStateShareBase::GetGuardStartBacId() {
    Mob* mob = m_mob08;
    int bacId = 0x36;
    if ((MobFlags78(mob) & 0x1000u) == 0 && (MobFlags54(mob) & 0x30u) != 0) {
        bacId = 0x39;
    }
    switch (MobCurBacId(mob)) {
    case 0x2bc:
    case 0x2c6:
    case 0x2c9:
    case 0x2cc:
        if (MobActionPtr(mob)->IsCurrentAnimFinished() == 0) {
            bacId = (bacId == 0x36) ? 0x2c2 : 0x2c3;
        }
        break;
    default:
        break;
    }
    return MobGetActionMapper(m_mob08)->ResolveBacId(m_mob08, bacId);
}

// 0x14011b080
int MobStateShareBase::GetIdleBacId() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x1000u) != 0) {
        return 0x02;
    }
    return ((MobFlags54(mob) & 0x30u) != 0) ? 0x03 : 0x02;
}

// 0x14011b0b0
int MobStateShareBase::GetRunLoopBacId() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x1000u) != 0) {
        return 0x0f;
    }
    return ((MobFlags54(mob) & 0x30u) != 0) ? 0x10 : 0x0f;
}

// 0x14011b0e0
int MobStateShareBase::GetRunStartBacId() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x1000u) != 0) {
        return 0x0d;
    }
    return ((MobFlags54(mob) & 0x30u) != 0) ? 0x0e : 0x0d;
}

// 0x14011b110
int MobStateShareBase::GetRunStopBacId() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x1000u) != 0) {
        return 0x11;
    }
    return ((MobFlags54(mob) & 0x30u) != 0) ? 0x12 : 0x11;
}

// 0x14011b140
int MobStateShareBase::GetDashBacId() {
    Mob* mob = m_mob08;
    if ((MobFlags78(mob) & 0x1000u) != 0) {
        return 0x13;
    }
    return ((MobFlags54(mob) & 0x30u) != 0) ? 0x14 : 0x13;
}

// 0x14011b170
int MobStateShareBase::CheckCancelTransition() {
    if (m_mob08->IsRemote() != 0) {
        return 0;
    }
    Mob* mob = m_mob08;
    int curState = MobCurStateId(mob);
    Command* cmd = MobCommand(mob);
    int allowHeld = 1;
    if (static_cast<unsigned int>(curState - 4) <= 2u || curState == 8) {
        allowHeld = 0;
    }

    // Cancel category 0x0002: movement / action transitions.
    if (cmd->vf37(0x0002, 0) != 0) {
        StatePadDevice* pad = GetCommandPad(cmd);
        if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
            allowHeld = 0;
        }
        int next = CheckMovementTransition(1, allowHeld, 0);
        if (next != 0) {
            if (next != MOB_STATE_JUMP ||
                (MobCheckJumpAllowed(m_mob08, 0) != 0 &&
                 MobCheckAltCancel(m_mob08) == 0 &&
                 (MobGetFlagsC8B00(m_mob08) & 0x10u) == 0)) {
                return next;
            }
        }
    }

    // Cancel category 0x4000: guard / auto-dodge.
    if (cmd->vf37(0x4000, 0) != 0) {
        if (m_mob08->GetGroup() == 0xe && (MobFlags58(m_mob08) & 3u) == 0) {
            Command* c = MobCommand(m_mob08);
            if (c != nullptr && c->vf08() != 0) {
                return MOB_STATE_DODGE;
            }
        } else {
            if (CanEnterGuard() != 0) {
                return MOB_STATE_GUARD;
            }
        }
    }

    // Cancel category 0x2000: jump / ascend cancel.
    if (cmd->vf37(0x2000, 0) != 0) {
        if (MobCommand(m_mob08)->vf15() != 0) {
            if (m_jumpHoldLatch24 != 0) {
                goto check_boost;
            }
        } else {
            m_jumpHoldLatch24 = 0;
        }
        StatePadDevice* pad = GetCommandPad(cmd);
        if (pad != nullptr && pad->m_btn18->IsActive() != 0 && pad->m_btnA8->IsActive() != 0) {
            allowHeld = 0;
        }
        if (m_mob08->GetGroup() != 0xb) {
            if ((allowHeld != 0 && CanEnterJumpHeld() != 0) || CanEnterJumpPressed() != 0) {
                if (CanEnterJumpBlock() == 0) {
                    return MOB_STATE_JUMP;
                }
            }
        }
    } else {
        m_jumpHoldLatch24 = MobCommand(m_mob08)->vf15();
    }

check_boost:
    // Cancel category 0x8000: boost dash cancel.
    if (cmd->vf37(0x8000, 0) != 0) {
        int cur = MobCurStateId(m_mob08);
        if ((cur != MOB_STATE_JUMP && cur != MOB_STATE_RISE && cur != MOB_STATE_FALL) &&
            CanEnterBoostDash() != 0) {
            if (m_mob08->Func0CFFE0() == 0) {
                return MOB_STATE_BOOST_DASH;
            }
        } else {
            Command* c = MobCommand(m_mob08);
            if (c != nullptr) {
                StatePadDevice* pad = GetCommandPad(c);
                if (pad == nullptr || pad->m_btn18->IsActive() == 0) {
                    Mob* m = m_mob08;
                    if (((MobFlags54(m) & 0x30u) == 0 || (MobFlags78(m) & 0x1000u) == 0) &&
                        (MobFlags78(m) & 0x8000u) == 0) {
                        int triggered = 0;
                        if (c->vf19() != 0) {
                            triggered = MobCommand(m_mob08)->vf29(0.6f);
                        } else if (c->vf20() != 0) {
                            triggered = MobCommand(m_mob08)->vf30(0.6f);
                        }
                        if (triggered != 0 && m_mob08->Func0CFFE0() == 0) {
                            return MOB_STATE_BOOST_DASH;
                        }
                    }
                }
            }
        }
    }

    // Limit Burst (0x4f).
    if (MobCurStateId(m_mob08) != MOB_STATE_OVERLIMIT && CanEnterOverlimit() != 0) {
        return MOB_STATE_OVERLIMIT;
    }

    // Flash Revive (0x50) from Guard/Dodge or early Skill BAC 0x1b3.
    int st = MobCurStateId(m_mob08);
    bool allowFlash = false;
    if (st >= MOB_STATE_GUARD && st <= MOB_STATE_DODGE) {
        allowFlash = true;
    } else if (st == MOB_STATE_SKILL && MobCurBacId(m_mob08) == 0x1b3) {
        int frames = static_cast<int>(MobCommand(m_mob08)->m_sinceCommitFramesDB8);
        if (frames < Command::GetMultiButtonWindow()) {
            allowFlash = true;
        }
    }
    if (allowFlash) {
        if (MobCurStateId(m_mob08) != MOB_STATE_FLASH_REVIVE && CanEnterFlashRevive() != 0) {
            return MOB_STATE_FLASH_REVIVE;
        }
    }

    return 0;
}

// 0x14011b510
int MobStateShareBase::CheckMovementTransition(int checkCurrent, int allowHeld, int skipRise) {
    if (m_mob08->IsRemote() != 0) {
        return 0;
    }
    int mapped = MobGetActionMapper(m_mob08)->CheckStateOverride(m_mob08, checkCurrent, allowHeld);
    if (mapped != 0) {
        return mapped;
    }
    if (m_mob08->GetGroup() != 0xb) {
        if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_JUMP) {
            if (CanEnterJumpPressed() != 0 && (MobFlags54(m_mob08) & 0x30u) == 0) {
                return MOB_STATE_JUMP;
            }
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_SUITE_HEIGHT) {
        Mob* mob = m_mob08;
        if (static_cast<unsigned int>(mob->GetMode40() - 1) > 1u &&
            (MobFlags78(mob) & 0x1000u) == 0 &&
            MobCheckHeight(mob, 1.0f) != 0) {
            StatePadDevice* pad = GetCommandPad(MobCommand(m_mob08));
            if (pad == nullptr || pad->m_btn18->IsActive() == 0 || pad->m_btnA8->IsActive() == 0) {
                if (MobCommand(m_mob08)->vf18() != 0) {
                    return MOB_STATE_SUITE_HEIGHT;
                }
            }
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_FALL) {
        if (CanEnterFall() != 0) {
            return MOB_STATE_FALL;
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_RISE) {
        if ((MobFlags54(m_mob08) & 0x30u) != 0 && CanEnterJumpHeld() != 0 && skipRise == 0) {
            return MOB_STATE_RISE;
        }
    }
    if (m_mob08->GetGroup() != 0xc) {
        if (m_mob08->GetGroup() == 0xe && (MobFlags58(m_mob08) & 3u) == 0) {
            Command* cmd = MobCommand(m_mob08);
            if (cmd != nullptr && cmd->vf08() != 0) {
                return MOB_STATE_DODGE;
            }
        } else if (CanEnterGuard() != 0) {
            return MOB_STATE_GUARD;
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_BOOST_DASH) {
        if (CanEnterBoostDash() != 0) {
            return MOB_STATE_BOOST_DASH;
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_RUN) {
        if (MobCommand(m_mob08)->vf29(0.6f) != 0) {
            return MOB_STATE_RUN;
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_OVERLIMIT) {
        if (CanEnterOverlimit() != 0) {
            return MOB_STATE_OVERLIMIT;
        }
    }
    if (checkCurrent != 0 || MobCurStateId(m_mob08) != MOB_STATE_FLASH_REVIVE) {
        if (CanEnterFlashRevive() != 0) {
            return MOB_STATE_FLASH_REVIVE;
        }
    }
    return 0;
}

// 0x14011b7b0
int MobStateShareBase::CheckMovementOrIdle(int checkCurrent, int allowHeld) {
    int next = CheckMovementTransition(checkCurrent, allowHeld, 0);
    if (next != 0) {
        return next;
    }
    return (MobFlags64(m_mob08) & 1u) != 0 ? MOB_STATE_SHOOTING_FW : MOB_STATE_FW;
}

// 0x14011b7f0
void MobStateShareBase::OnEnter() {
    Mob* mob = m_mob08;
    m_active10 = 1;
    if (mob->IsRemote() == 0 || MobVal273C(mob) != 1) {
        m_mob08->Awoken3BE0(m_stateFlags20);
    }
}

// 0x14011b840
int MobStateShareBase::IsTargetBeyondDistSq(float distSq) {
    if (HasAnyLockTarget(m_mob08) == 0) {
        return 0;
    }
    if (distSq < 0.0f) {
        distSq = 25.0f;
    }
    uint8_t* raw = reinterpret_cast<uint8_t*>(m_mob08);
    __m128 diff = _mm_sub_ps(_mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x440)),
                             _mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x430)));
    Eva::EmVector v;
    v.v = diff;
    if (MobGetSub1FD0A(raw + 0x1fd0) != nullptr) {
        Eva::EmVector tmp;
        v = *MobGetSub1FD0VecA(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    if (MobGetSub1FD0B(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0) != nullptr) {
        Eva::EmVector tmp;
        v = *MobGetSub1FD0VecB(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    float lenSq = v.y * v.y + v.x * v.x + v.z * v.z;
    return lenSq > distSq ? 1 : 0;
}

// 0x14011b9f0
int MobStateShareBase::IsTargetWithinDistSq(float distSq) {
    if (HasAnyLockTarget(m_mob08) == 0) {
        return 0;
    }
    if (distSq < 0.0f) {
        distSq = 25.0f;
    }
    uint8_t* raw = reinterpret_cast<uint8_t*>(m_mob08);
    __m128 diff = _mm_sub_ps(_mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x440)),
                             _mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x430)));
    Eva::EmVector v;
    v.v = diff;
    if (MobGetSub1FD0A(raw + 0x1fd0) != nullptr) {
        Eva::EmVector tmp;
        v = *MobGetSub1FD0VecA(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    if (MobGetSub1FD0B(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0) != nullptr) {
        Eva::EmVector tmp;
        v = *MobGetSub1FD0VecB(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    float lenSq = v.y * v.y + v.x * v.x + v.z * v.z;
    return lenSq < distSq ? 1 : 0;
}

// 0x14011bba0
void MobStateShareBase::FaceTarget(int setPitch, int setYaw) {
    if ((MobFlags5C(m_mob08) & 0x200u) != 0) {
        return;
    }
    if (HasAnyLockTarget(m_mob08) == 0) {
        MobSetPitch(m_mob08, 0.0f, 0);
        return;
    }
    uint8_t* raw = reinterpret_cast<uint8_t*>(m_mob08);
    Eva::EmVector dir;
    dir.v = _mm_sub_ps(_mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x450)),
                       _mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x430)));
    dir = Normalize3(dir);

    uint8_t* sub = raw + 0x1fd0;
    if (static_cast<unsigned int>(*reinterpret_cast<int*>(sub + 0x164)) <= 1u) {
        Mob* subMob = *reinterpret_cast<Mob**>(sub + 0x50);
        if (subMob != nullptr && subMob->GetGroup() == 0xc) {
            Eva::EmVector tmp;
            __m128 selfPos = _mm_loadu_ps(
                reinterpret_cast<const float*>(reinterpret_cast<uint8_t*>(m_mob08) + 0x1a70));
            dir.v = _mm_sub_ps(MobGetSub1FD0Pos(sub, &tmp)->v, selfPos);
            dir = Normalize3(dir);
        }
    }
    if (MobGetSub1FD0A(sub) != nullptr) {
        Eva::EmVector tmp;
        dir = *MobGetSub1FD0VecA(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    if (MobGetSub1FD0B(sub) != nullptr) {
        Eva::EmVector tmp;
        dir = *MobGetSub1FD0VecB(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    if (MobGetSub1FD0C(sub) != nullptr) {
        Eva::EmVector tmp;
        dir = *MobGetSub1FD0VecC(reinterpret_cast<uint8_t*>(m_mob08) + 0x1fd0, &tmp);
    }
    if (setYaw != 0) {
        MobSetFaceDir(m_mob08, &dir, 0);
    }
    float pitch = 0.0f;
    if (setPitch != 0) {
        float angle = 0.0f;
        DirToAngles(&dir, nullptr, &angle, nullptr);
        pitch = -angle;
    }
    MobSetPitch(m_mob08, pitch, 0);
}

// 0x14011be70
void MobStateShareBase::FaceTargetPitchOnly() {
    if (HasAnyLockTarget(m_mob08) == 0) {
        MobSetPitch(m_mob08, 0.0f, 0);
        return;
    }
    uint8_t* raw = reinterpret_cast<uint8_t*>(m_mob08);
    uint8_t* sub = raw + 0x1fd0;
    Eva::EmVector dir;
    dir.v = _mm_sub_ps(_mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x440)),
                       _mm_loadu_ps(reinterpret_cast<const float*>(raw + 0x430)));
    if (static_cast<unsigned int>(*reinterpret_cast<int*>(sub + 0x164)) <= 1u) {
        Mob* subMob = *reinterpret_cast<Mob**>(sub + 0x50);
        if (subMob != nullptr && subMob->GetGroup() == 0xc) {
            Eva::EmVector tmp;
            __m128 selfPos = _mm_loadu_ps(
                reinterpret_cast<const float*>(reinterpret_cast<uint8_t*>(m_mob08) + 0x1a70));
            dir.v = _mm_sub_ps(MobGetSub1FD0Pos(sub, &tmp)->v, selfPos);
            dir = Normalize3(dir);
        }
    }
    if (MobGetSub1FD0A(sub) != nullptr) {
        Eva::EmVector tmp;
        dir = *MobGetSub1FD0VecA(sub, &tmp);
    }
    if (MobGetSub1FD0B(sub) != nullptr) {
        Eva::EmVector tmp;
        dir = *MobGetSub1FD0VecB(sub, &tmp);
    }
    if (MobGetSub1FD0C(sub) != nullptr) {
        Eva::EmVector tmp;
        dir = *MobGetSub1FD0VecC(sub, &tmp);
    }
    float angle = 0.0f;
    DirToAngles(&dir, nullptr, &angle, nullptr);
    MobSetPitch(m_mob08, -angle, 0);
}

// 0x14011c070
void MobStateShareBase::SetPosition(const Eva::EmVector& pos) {
    Mob* mob = m_mob08;
    if (mob->IsRemote() == 0 || MobVal273C(mob) != 1) {
        uint8_t* raw = reinterpret_cast<uint8_t*>(m_mob08);
        *reinterpret_cast<Eva::EmVector*>(raw + 0x1a70) = pos;
        *reinterpret_cast<float*>(raw + 0x1a7c) = 1.0f;
    }
}

// 0x14011c120
int MobStateShareBase::CheckJumpLanding(int fromAir, float startY) {
    Mob* mob = m_mob08;
    if (fromAir != 0) {
        Eva::EmVector pos;
        if (startY >= MobGetCenterPos(mob, &pos)->y - 0.25f) {
            return 1;
        }
        mob = m_mob08;
    }
    if (MobCheckJumpAllowed(mob, 0) != 0) {
        return 1;
    }
    return 0;
}

// 0x14011c190
int MobStateShareBase::IsJumpMoving() {
    if (!IsMobInAir(m_mob08)) {
        return 0;
    }
    int table = GetActionGroupOffset();
    if (GetMobAction()->IsCurrentActionInTable(table)) {
        return 0;
    }
    if (GetMobAction()->IsCurrentActionInTable(table + 4)) {
        return 0;
    }
    return 1;
}

// 0x14011c200
Eva::EmVector MobStateShareBase::GetJumpAccel() {
    Eva::EmVector accel = MobField<Eva::EmVector>(m_mob08, 0x1aa0);
    if (accel.y == 0.0f) {
        accel.y = *reinterpret_cast<float*>(MobField<uint8_t*>(m_mob08, 0x1218) + 0x20);
    }
    return accel;
}

// 0x14011c230
int MobStateShareBase::GetActionTableId(int arg1, int arg2) {
    return MobActionPtr(m_mob08)->GetActionTableId(arg1, arg2);
}

// 0x14011c240
int MobStateShareBase::GetActionGroupOffset() {
    return MobActionPtr(m_mob08)->GetActionGroupOffset();
}

// 0x14011c250
Eva::EmVector MobStateShareBase::GetJumpVelocity(float time) {
    if ((MobFlags54(m_mob08) & 0x30) == 0) {
        return Eva::EmMathConst::vW;
    }
    Eva::EmVector velocity = MobField<Eva::EmVector>(m_mob08, 0x1a90);
    Eva::EmVector accel = GetJumpAccel();
    velocity = velocity + Scale(accel, time * 60.0f);
    if (velocity.y < -0.2f) {
        velocity.y = -0.2f;
    }
    return velocity;
}

// 0x14011c310
int MobStateShareBase::CanEnterJumpBlock() {
    if ((MobFlags78(m_mob08) & 0x1000) == 0 &&
        ((MobGetFlagsC8B00(m_mob08) & 0x10) != 0 || (MobFlags54(m_mob08) & 0x30) != 0 ||
         MobCheckHeight(m_mob08, 0.5f) != 0)) {
        return 1;
    }
    return 0;
}

// 0x14011c360
void MobStateShareBase::MoveJump(float dt, float time, int fromAir, float startY) {
    Eva::EmVector pos;
    MobGetCenterPos(m_mob08, &pos);
    float scale = MobField<float>(m_mob08, 0x1e0);
    if (fromAir != 0) {
        if (MobActionPtr(m_mob08)->IsCurrentActionInTable(GetActionGroupOffset() + 4)) {
            pos.y = startY;
        } else {
            if (!IsJumpMoving()) {
                return;
            }
            Eva::EmVector accel = GetJumpAccel();
            Eva::EmVector velocity = Scale(GetJumpVelocity(time), scale);
            float frames = dt * 60.0f;
            Eva::EmVector fall = Scale(Scale(Scale(accel, 0.5f), frames), frames);
            pos = pos + (Scale(velocity, frames) + fall);
            pos.w = 1.0f;
            if (pos.y < startY) {
                pos.y = startY;
            }
        }
    } else {
        if (!IsJumpMoving()) {
            return;
        }
            Eva::EmVector accel = GetJumpAccel();
            Eva::EmVector velocity = Scale(GetJumpVelocity(time), scale);
            float frames = dt * 60.0f;
            Eva::EmVector fall = Scale(Scale(Scale(accel, 0.5f), frames), frames);
            pos = pos + (Scale(velocity, frames) + fall);
        pos.w = 1.0f;
    }
    SetPosition(pos);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
