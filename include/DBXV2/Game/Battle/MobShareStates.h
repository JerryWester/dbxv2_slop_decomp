// Fighter states that have no source file of their own yet. Layouts and
// constructors come from the state factory (MobStateShareBase::Create,
// 0x140118f20); move a class to its own header when its unit is decompiled.
// Fields the constructor does not set are sized, not identified.
#pragma once
#include <list>
#include <string>

#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

struct MobDm2BrgItem {
    void* m_unk00[2];
};
struct MobDm2BblItem {
    void* m_unk00[3];
};

class MobShareStateSuiteHeight : public MobStateShareBase {
public:
    explicit MobShareStateSuiteHeight(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SUITE_HEIGHT, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140137060
    void OnExit() override;                   // [2] 0x140137010
    int OnUpdate(float dt) override;          // [3] 0x140137140
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateSuiteHeight) == 0x30, "MobShareStateSuiteHeight size");

class MobShareStateShootingFw : public MobStateShareBase {
public:
    explicit MobShareStateShootingFw(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SHOOTING_FW, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401336c0
    int OnUpdate(float dt) override;          // [3] 0x140133910
    virtual void Reset();                     // [16] 0x140133fa0

private:
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_value34;
};
static_assert(sizeof(MobShareStateShootingFw) == 0x38, "MobShareStateShootingFw size");

class MobShareStateBound : public MobStateShareBase {
public:
    explicit MobShareStateBound(Mob* mob) : MobStateShareBase(mob, MOB_STATE_BOUND, -1) {}
    void OnEnter() override;                  // [1] 0x1401247b0
    int OnUpdate(float dt) override;          // [3] 0x140124920
};
static_assert(sizeof(MobShareStateBound) == 0x28, "MobShareStateBound size");

class MobShareStateDownRecovery : public MobStateShareBase {
public:
    explicit MobShareStateDownRecovery(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DOWN_RECOVERY, -1) {}
    void OnEnter() override;                  // [1] 0x140129760
    int OnUpdate(float dt) override;          // [3] 0x140129c50
};
static_assert(sizeof(MobShareStateDownRecovery) == 0x28, "MobShareStateDownRecovery size");

class MobShareStateYorokeDamage : public MobStateShareBase {
public:
    explicit MobShareStateYorokeDamage(Mob* mob) : MobStateShareBase(mob, MOB_STATE_YOROKE_DAMAGE, -1) {}
    void OnEnter() override;                  // [1] 0x14013a3e0
    int OnUpdate(float dt) override;          // [3] 0x14012b160
};
static_assert(sizeof(MobShareStateYorokeDamage) == 0x28, "MobShareStateYorokeDamage size");

class MobShareStateReceive : public MobStateShareBase {
public:
    explicit MobShareStateReceive(Mob* mob) : MobStateShareBase(mob, MOB_STATE_RECEIVE, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401316b0
    int OnUpdate(float dt) override;          // [3] 0x140131770
    virtual void Reset();                     // [16] 0x140131be0

private:
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_value34;
};
static_assert(sizeof(MobShareStateReceive) == 0x38, "MobShareStateReceive size");

class MobShareStateSwaySkill : public MobStateShareBase {
public:
    explicit MobShareStateSwaySkill(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY_SKILL, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401379e0
    int OnUpdate(float dt) override;          // [3] 0x14012f230
    virtual void Reset();                     // [16] 0x14001f580
};
static_assert(sizeof(MobShareStateSwaySkill) == 0x28, "MobShareStateSwaySkill size");

class MobShareStateSwayGKS : public MobStateShareBase {
public:
    explicit MobShareStateSwayGKS(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY_GKS, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140137890
    int OnUpdate(float dt) override;          // [3] 0x1401376f0
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateSwayGKS) == 0x30, "MobShareStateSwayGKS size");

class MobShareStateSwayFOK : public MobStateShareBase {
public:
    explicit MobShareStateSwayFOK(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY_FOK, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140137740
    int OnUpdate(float dt) override;          // [3] 0x1401376f0
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateSwayFOK) == 0x30, "MobShareStateSwayFOK size");

class MobShareStateSwayAvater : public MobStateShareBase {
public:
    explicit MobShareStateSwayAvater(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY_AVATER, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401375a0
    int OnUpdate(float dt) override;          // [3] 0x1401376f0
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateSwayAvater) == 0x30, "MobShareStateSwayAvater size");

class MobShareStateInvincibleSway : public MobStateShareBase {
public:
    explicit MobShareStateInvincibleSway(Mob* mob) : MobStateShareBase(mob, MOB_STATE_INVINCIBLE_SWAY, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x14012f130
    int OnUpdate(float dt) override;          // [3] 0x14012f230
    virtual void Reset();                     // [16] 0x14001f580
};
static_assert(sizeof(MobShareStateInvincibleSway) == 0x28, "MobShareStateInvincibleSway size");

class MobShareStateFloatDown : public MobStateShareBase {
public:
    explicit MobShareStateFloatDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_FLOAT_DOWN, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x14012ba20
    int OnUpdate(float dt) override;          // [3] 0x14012bba0
    virtual void Reset();                     // [16] 0x14012bee0

private:
    unsigned char m_data28[0x58];
};
static_assert(sizeof(MobShareStateFloatDown) == 0x80, "MobShareStateFloatDown size");

class MobShareStateSpinDown : public MobStateShareBase {
public:
    explicit MobShareStateSpinDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SPIN_DOWN, -1), m_value70(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401356f0
    int OnUpdate(float dt) override;          // [3] 0x140135890
    virtual void Reset();                     // [16] 0x140029c70

private:
    unsigned char m_data28[0x48];
    int m_value70;
    unsigned char m_data74[0x0c];
};
static_assert(sizeof(MobShareStateSpinDown) == 0x80, "MobShareStateSpinDown size");

class MobShareStateWallDown : public MobStateShareBase {
public:
    explicit MobShareStateWallDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_WALL_DOWN, -1) {}
    void OnEnter() override;                  // [1] 0x14013a090
    int OnUpdate(float dt) override;          // [3] 0x14013a290
    void OnPostUpdate(float dt) override;     // [4] 0x14013a1a0
};
static_assert(sizeof(MobShareStateWallDown) == 0x28, "MobShareStateWallDown size");

class MobShareStateKuzureDown : public MobStateShareBase {
public:
    explicit MobShareStateKuzureDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_KUZURE_DOWN, 0xaf) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x140130110
};
static_assert(sizeof(MobShareStateKuzureDown) == 0x28, "MobShareStateKuzureDown size");

class MobShareStateSquashDown : public MobStateShareBase {
public:
    explicit MobShareStateSquashDown(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SQUASH_DOWN, -1) {}
    void OnEnter() override;                  // [1] 0x140135ab0
    int OnUpdate(float dt) override;          // [3] 0x140135b20
};
static_assert(sizeof(MobShareStateSquashDown) == 0x28, "MobShareStateSquashDown size");

class MobShareStateLargeShotDamage : public MobStateShareBase {
public:
    explicit MobShareStateLargeShotDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_LARGE_SHOT_DAMAGE, -1) {}
    void OnEnter() override;                  // [1] 0x1401301e0
    void OnExit() override;                   // [2] 0x140130190
    int OnUpdate(float dt) override;          // [3] 0x140130270
};
static_assert(sizeof(MobShareStateLargeShotDamage) == 0x28, "MobShareStateLargeShotDamage size");

class MobShareStateTaiyou : public MobStateShareBase {
public:
    explicit MobShareStateTaiyou(Mob* mob) : MobStateShareBase(mob, MOB_STATE_TAIYOU, -1) {}
    void OnEnter() override;                  // [1] 0x140137ae0
    int OnUpdate(float dt) override;          // [3] 0x14012b160
};
static_assert(sizeof(MobShareStateTaiyou) == 0x28, "MobShareStateTaiyou size");

class MobShareStateShockDamage : public MobStateShareBase {
public:
    explicit MobShareStateShockDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_SHOCK_DAMAGE, -1), m_value28(0) {}
    void OnEnter() override;                  // [1] 0x140133530
    void OnExit() override;                   // [2] 0x1401334d0
    int OnUpdate(float dt) override;          // [3] 0x140133600

private:
    int m_value28;
};
static_assert(sizeof(MobShareStateShockDamage) == 0x30, "MobShareStateShockDamage size");

class MobShareStateSleepDamage : public MobStateShareBase {
public:
    explicit MobShareStateSleepDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_SLEEP_DAMAGE, -1), m_value28(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401354d0
    void OnExit() override;                   // [2] 0x140135460
    int OnUpdate(float dt) override;          // [3] 0x1401355e0
    virtual void Reset();                     // [16] 0x1401356e0

private:
    int m_value28;
};
static_assert(sizeof(MobShareStateSleepDamage) == 0x30, "MobShareStateSleepDamage size");

class MobShareStateParalysisDamage : public MobStateShareBase {
public:
    explicit MobShareStateParalysisDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_PARALYSIS_DAMAGE, -1), m_value28(0) {}
    void OnEnter() override;                  // [1] 0x140131210
    void OnExit() override;                   // [2] 0x1401311a0
    int OnUpdate(float dt) override;          // [3] 0x1401312d0

private:
    int m_value28;
};
static_assert(sizeof(MobShareStateParalysisDamage) == 0x30, "MobShareStateParalysisDamage size");

class MobShareStateStopDamage : public MobStateShareBase {
public:
    explicit MobShareStateStopDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STOP_DAMAGE, -1), m_value28(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401369e0
    void OnExit() override;                   // [2] 0x1401368a0
    int OnUpdate(float dt) override;          // [3] 0x140136d00
    virtual void Reset();                     // [16] 0x140136e00

private:
    int m_value28;
    unsigned char m_data2c[0x14];
};
static_assert(sizeof(MobShareStateStopDamage) == 0x40, "MobShareStateStopDamage size");

class MobShareStateCmnReaction : public MobStateShareBase {
public:
    explicit MobShareStateCmnReaction(Mob* mob) : MobStateShareBase(mob, MOB_STATE_CMN_REACTION, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140124ce0
    int OnUpdate(float dt) override;          // [3] 0x140124e00
    virtual void Reset();                     // [16] 0x140124ee0

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateCmnReaction) == 0x30, "MobShareStateCmnReaction size");

class MobShareStateProvocation : public MobStateShareBase {
public:
    explicit MobShareStateProvocation(Mob* mob) : MobStateShareBase(mob, MOB_STATE_PROVOCATION, -1) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x140131610
};
static_assert(sizeof(MobShareStateProvocation) == 0x28, "MobShareStateProvocation size");

class MobShareStateHypnoPrev : public MobStateShareBase {
public:
    explicit MobShareStateHypnoPrev(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HYPNO_PREV, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x14012edc0
    void OnExit() override;                   // [2] 0x14012edb0
    int OnUpdate(float dt) override;          // [3] 0x14012ee20
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateHypnoPrev) == 0x30, "MobShareStateHypnoPrev size");

class MobShareStateHypno : public MobStateShareBase {
public:
    explicit MobShareStateHypno(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HYPNO, -1) {}
    void OnEnter() override;                  // [1] 0x14012ec10
    int OnUpdate(float dt) override;          // [3] 0x14012ecb0
};
static_assert(sizeof(MobShareStateHypno) == 0x28, "MobShareStateHypno size");

class MobShareStateHypnoRecovery : public MobStateShareBase {
public:
    explicit MobShareStateHypnoRecovery(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HYPNO_RECOVERY, -1) {}
    void OnEnter() override;                  // [1] 0x14012ef90
    void OnExit() override;                   // [2] 0x14012ef40
    int OnUpdate(float dt) override;          // [3] 0x14012efd0
};
static_assert(sizeof(MobShareStateHypnoRecovery) == 0x28, "MobShareStateHypnoRecovery size");

class MobShareStateLockSkill : public MobStateShareBase {
public:
    explicit MobShareStateLockSkill(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_LOCK_SKILL, -1), m_value28(0) {}
    void OnEnter() override;                  // [1] 0x140130330
    void OnExit() override;                   // [2] 0x1401302d0
    int OnUpdate(float dt) override;          // [3] 0x1401306e0

private:
    int m_value28;
};
static_assert(sizeof(MobShareStateLockSkill) == 0x30, "MobShareStateLockSkill size");

class MobShareStateLockSkillDamage : public MobStateShareBase {
public:
    explicit MobShareStateLockSkillDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_LOCK_SKILL_DAMAGE, -1), m_ptr28(nullptr), m_value30(0) {
        m_vec40.v = Eva::EmMathConst::vZero.v;
        m_ptr50 = nullptr;
    }
    void OnEnter() override;                  // [1] 0x140130490
    void OnExit() override;                   // [2] 0x1401302e0
    int OnUpdate(float dt) override;          // [3] 0x140130d10

private:
    void* m_ptr28;
    int m_value30;
    Eva::EmVector m_vec40;
    void* m_ptr50;
};
static_assert(sizeof(MobShareStateLockSkillDamage) == 0x60, "MobShareStateLockSkillDamage size");

class MobShareStateWaitSsp : public MobStateShareBase {
public:
    explicit MobShareStateWaitSsp(Mob* mob) : MobStateShareBase(mob, MOB_STATE_WAIT_SSP, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140139ad0
    int OnUpdate(float dt) override;          // [3] 0x140139b30
    virtual void Reset();                     // [16] 0x140139c30

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateWaitSsp) == 0x30, "MobShareStateWaitSsp size");

class MobShareStateTagJoin : public MobStateShareBase {
public:
    explicit MobShareStateTagJoin(Mob* mob) : MobStateShareBase(mob, MOB_STATE_TAG_JOIN, -1) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x14001fa10
};
static_assert(sizeof(MobShareStateTagJoin) == 0x28, "MobShareStateTagJoin size");

class MobShareStateUltComb : public MobStateShareBase {
public:
    explicit MobShareStateUltComb(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_ULT_COMB, -1), m_value2c(0), m_value3c(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140138130
    void OnExit() override;                   // [2] 0x140138110
    int OnUpdate(float dt) override;          // [3] 0x140138220
    void OnPostUpdate(float dt) override;     // [4] 0x1401381e0
    virtual void Reset();                     // [16] 0x140138540

private:
    int m_value28;
    int m_value2c;
    int m_data30[3];
    int m_value3c;
    unsigned char m_data40[0x28];
};
static_assert(sizeof(MobShareStateUltComb) == 0x68, "MobShareStateUltComb size");

class MobShareStateUltCombKurai : public MobStateShareBase {
public:
    explicit MobShareStateUltCombKurai(Mob* mob) : MobStateShareBase(mob, MOB_STATE_ULT_COMB_KURAI, -1) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x140139980
};
static_assert(sizeof(MobShareStateUltCombKurai) == 0x28, "MobShareStateUltCombKurai size");

class MobShareStateHirameki : public MobStateShareBase {
public:
    explicit MobShareStateHirameki(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HIRAMEKI, -1) {}
    void OnEnter() override;                  // [1] 0x14012eb00
    int OnUpdate(float dt) override;          // [3] 0x14012eb60
};
static_assert(sizeof(MobShareStateHirameki) == 0x28, "MobShareStateHirameki size");

class MobShareStateEvent : public MobStateShareBase {
public:
    explicit MobShareStateEvent(Mob* mob) : MobStateShareBase(mob, MOB_STATE_EVENT, -1) {}
    void OnEnter() override;                  // [1] 0x140129d10
    int OnUpdate(float dt) override;          // [3] 0x140129d90
};
static_assert(sizeof(MobShareStateEvent) == 0x28, "MobShareStateEvent size");

class MobShareStateRebirth : public MobStateShareBase {
public:
    explicit MobShareStateRebirth(Mob* mob) : MobStateShareBase(mob, MOB_STATE_REBIRTH, -1) {}
    void OnEnter() override;                  // [1] 0x140131660
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140129030
};
static_assert(sizeof(MobShareStateRebirth) == 0x28, "MobShareStateRebirth size");

class MobShareStateDead : public MobStateShareBase {
public:
    explicit MobShareStateDead(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DEAD, -1) {}
    void OnEnter() override;                  // [1] 0x140128fe0
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140129030
};
static_assert(sizeof(MobShareStateDead) == 0x28, "MobShareStateDead size");

class MobShareStateRecovery : public MobStateShareBase {
public:
    explicit MobShareStateRecovery(Mob* mob) : MobStateShareBase(mob, MOB_STATE_RECOVERY, -1), m_value28(0) {}
    void OnEnter() override;                  // [1] 0x140131c00
    void OnExit() override;                   // [2] 0x140131bf0
    int OnUpdate(float dt) override;          // [3] 0x140131c60

private:
    int m_value28;
};
static_assert(sizeof(MobShareStateRecovery) == 0x30, "MobShareStateRecovery size");

class MobShareStateDokabaki : public MobStateShareBase {
public:
    explicit MobShareStateDokabaki(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DOKABAKI, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140129110
    void OnExit() override;                   // [2] 0x140129100
    int OnUpdate(float dt) override;          // [3] 0x140129320
    virtual void Reset();                     // [16] 0x140124ee0

private:
    int m_value28;
    int m_value2c;
};
static_assert(sizeof(MobShareStateDokabaki) == 0x30, "MobShareStateDokabaki size");

class MobShareStateUseItem : public MobStateShareBase {
public:
    explicit MobShareStateUseItem(Mob* mob) : MobStateShareBase(mob, MOB_STATE_USE_ITEM, -1) {}
    void OnEnter() override;                  // [1] 0x140139990
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140139a00
};
static_assert(sizeof(MobShareStateUseItem) == 0x28, "MobShareStateUseItem size");

class MobShareStateExSkillDm2Brg : public MobStateShareBase {
public:
    explicit MobShareStateExSkillDm2Brg(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_EX_SKILL_DM2_BRG, -1), m_ptr48(nullptr) {}
    ~MobShareStateExSkillDm2Brg() override {}
    void OnEnter() override;                  // [1] 0x14012a680
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x14012af60

private:
    std::list<MobDm2BrgItem> m_list28;
    std::list<MobDm2BrgItem> m_list38;
    void* m_ptr48;
};
static_assert(sizeof(MobShareStateExSkillDm2Brg) == 0x50, "MobShareStateExSkillDm2Brg size");

class MobShareStateExSkillDm2Bbl : public MobStateShareBase {
public:
    explicit MobShareStateExSkillDm2Bbl(Mob* mob) : MobStateShareBase(mob, MOB_STATE_EX_SKILL_DM2_BBL, -1) {}
    ~MobShareStateExSkillDm2Bbl() override {}
    void OnEnter() override;                  // [1] 0x14012a0e0
    void OnExit() override;                   // [2] 0x14012a040
    int OnUpdate(float dt) override;          // [3] 0x14012ac70

private:
    Eva::EmRandom m_random28;
    std::list<MobDm2BblItem> m_list38;
};
static_assert(sizeof(MobShareStateExSkillDm2Bbl) == 0x48, "MobShareStateExSkillDm2Bbl size");

class MobShareStateExSkillDm2Warp : public MobStateShareBase {
public:
    explicit MobShareStateExSkillDm2Warp(Mob* mob) : MobStateShareBase(mob, MOB_STATE_EX_SKILL_DM2_WARP, -1) {}
    void OnEnter() override;                  // [1] 0x14012a6a0
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x14012b160
};
static_assert(sizeof(MobShareStateExSkillDm2Warp) == 0x28, "MobShareStateExSkillDm2Warp size");

class MobSharedStateOverlimit : public MobStateShareBase {
public:
    explicit MobSharedStateOverlimit(Mob* mob) : MobStateShareBase(mob, MOB_STATE_OVERLIMIT, -1) {}
    void OnEnter() override;                  // [1] 0x140131090
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x14012b9c0
};
static_assert(sizeof(MobSharedStateOverlimit) == 0x28, "MobSharedStateOverlimit size");

class MobSharedStateFlashRevive : public MobStateShareBase {
public:
    explicit MobSharedStateFlashRevive(Mob* mob) : MobStateShareBase(mob, MOB_STATE_FLASH_REVIVE, -1) {}
    void OnEnter() override;                  // [1] 0x14012b980
    int OnUpdate(float dt) override;          // [3] 0x14012b9c0
};
static_assert(sizeof(MobSharedStateFlashRevive) == 0x28, "MobSharedStateFlashRevive size");

class MobShareStatePlayerRaidHypno : public MobStateShareBase {
public:
    explicit MobShareStatePlayerRaidHypno(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_PLAYER_RAID_HYPNO, -1) {}
    void OnEnter() override;                  // [1] 0x1401313d0
    void OnExit() override;                   // [2] 0x14012edb0
    int OnUpdate(float dt) override;          // [3] 0x140131420
};
static_assert(sizeof(MobShareStatePlayerRaidHypno) == 0x28, "MobShareStatePlayerRaidHypno size");

class MobShareStatePlayerRaidHypnoRecovery : public MobStateShareBase {
public:
    explicit MobShareStatePlayerRaidHypnoRecovery(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_PLAYER_RAID_HYPNO_RECOVERY, -1) {}
    void OnEnter() override;                  // [1] 0x1401314d0
    void OnExit() override;                   // [2] 0x140131480
    int OnUpdate(float dt) override;          // [3] 0x140131510
};
static_assert(sizeof(MobShareStatePlayerRaidHypnoRecovery) == 0x28, "MobShareStatePlayerRaidHypnoRecovery size");

class MobShareStateStageReturningPrepare : public MobStateShareBase {
public:
    explicit MobShareStateStageReturningPrepare(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STAGE_RETURNING_PREPARE, -1) {
        Reset();
    }
    ~MobShareStateStageReturningPrepare() override {}
    void OnEnter() override;                  // [1] 0x140135ba0
    int OnUpdate(float dt) override;          // [3] 0x140135e00
    virtual void Reset();                     // [16] 0x1401361e0

private:
    void* m_unk28;
    std::string m_name30;
    unsigned char m_data50[0x18];
};
static_assert(sizeof(MobShareStateStageReturningPrepare) == 0x68, "MobShareStateStageReturningPrepare size");

class MobShareStateStageReturningRecovery : public MobStateShareBase {
public:
    explicit MobShareStateStageReturningRecovery(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STAGE_RETURNING_RECOVERY, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140136230
    int OnUpdate(float dt) override;          // [3] 0x1401362c0
    virtual void Reset();                     // [16] 0x140133fa0

private:
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_value34;
};
static_assert(sizeof(MobShareStateStageReturningRecovery) == 0x38, "MobShareStateStageReturningRecovery size");

class MobShareStateUseItemZenoh : public MobStateShareBase {
public:
    explicit MobShareStateUseItemZenoh(Mob* mob) : MobStateShareBase(mob, MOB_STATE_USE_ITEM_ZENOH, -1) {}
    void OnEnter() override;                  // [1] 0x140139a60
    void OnExit() override;                   // [2] 0x14001f580
    int OnUpdate(float dt) override;          // [3] 0x140139a00
};
static_assert(sizeof(MobShareStateUseItemZenoh) == 0x28, "MobShareStateUseItemZenoh size");

class MobShareStateGuardDash : public MobStateShareBase {
public:
    explicit MobShareStateGuardDash(Mob* mob);  // 0x14012cd70
    ~MobShareStateGuardDash() override;
    void OnEnter() override;                  // [1] 0x14012cf40
    void OnExit() override;                   // [2] 0x14012ceb0
    int OnUpdate(float dt) override;          // [3] 0x14012d210
    float GetElapsedTime() override;          // [5] 0x14011b7e0
    float vf06() override;                    // [6] 0x14012cf30

private:
    int m_value28;
    int m_value2c;
    float m_dir30[4];
    unsigned char m_data40[0x1f0];
};
static_assert(sizeof(MobShareStateGuardDash) == 0x230, "MobShareStateGuardDash size");

class MobShareStateGuardRun : public MobStateShareBase {
public:
    explicit MobShareStateGuardRun(Mob* mob);  // 0x14012ddf0
    ~MobShareStateGuardRun() override;
    void OnEnter() override;                  // [1] 0x14012dfa0
    void OnExit() override;                   // [2] 0x14012dec0
    int OnUpdate(float dt) override;          // [3] 0x14012e110
    float GetElapsedTime() override;          // [5] 0x14012df10
    float vf06() override;                    // [6] 0x14012df80

private:
    unsigned char m_data28[0x20];
};
static_assert(sizeof(MobShareStateGuardRun) == 0x48, "MobShareStateGuardRun size");

// Shared base of the two time stop states (0x140f720b0).
class MobShareStateTimeStopDamageBase : public MobStateShareBase {
public:
    MobShareStateTimeStopDamageBase(Mob* mob, int stateId, int flags, const char* name);  // 0x140137b40
    void OnEnter() override;                  // [1] 0x140130100
    virtual void Reset();                     // [16] 0x14001f580

protected:
    int m_duration28;  // +0x28 16.16 frames
    int m_value2c;     // +0x2c set to 1
};
static_assert(sizeof(MobShareStateTimeStopDamageBase) == 0x30, "MobShareStateTimeStopDamageBase size");

class MobShareStateTimeStopDamage : public MobShareStateTimeStopDamageBase {
public:
    explicit MobShareStateTimeStopDamage(Mob* mob)
        : MobShareStateTimeStopDamageBase(mob, MOB_STATE_TIME_STOP_DAMAGE, -1, "kMobStateType_TimeStopDamage"), m_value30(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140137df0
    void OnExit() override;                   // [2] 0x140137d20
    int OnUpdate(float dt) override;          // [3] 0x140137f60
    void Reset() override;                     // [16] 0x140138100

private:
    int m_value30;
    int m_data34[3];
};
static_assert(sizeof(MobShareStateTimeStopDamage) == 0x40, "MobShareStateTimeStopDamage size");

class MobShareStateTimeStopDamageRelease : public MobShareStateTimeStopDamageBase {
public:
    explicit MobShareStateTimeStopDamageRelease(Mob* mob)
        : MobShareStateTimeStopDamageBase(mob, MOB_STATE_TIME_STOP_DAMAGE_RELEASE, -1, "kMobStateType_TimeStopDamageRelease") {}
    void OnEnter() override;                  // [1] 0x140137f30
    void OnExit() override;                   // [2] 0x140137dd0
    int OnUpdate(float dt) override;          // [3] 0x140138040
};
static_assert(sizeof(MobShareStateTimeStopDamageRelease) == 0x30, "MobShareStateTimeStopDamageRelease size");

// Ids shared by the states of a combination attack, -1 when unset (GUESS).
struct MobCombiIds {
    MobCombiIds() : m_id00(-1), m_id04(-1) {}
    int m_id00;
    int m_id04;
};
struct MobCombiActivationIds {
    MobCombiActivationIds() : m_id00(-1), m_id04(-1), m_id08(-1) {}
    int m_id00;
    int m_id04;
    int m_id08;
};
struct __declspec(align(16)) MobCombiMove {
    uint64_t m_data00[4];
};
class MobShareStateCombiStarterBase : public MobStateShareBase {
public:
    MobShareStateCombiStarterBase(Mob* mob, int stateId, int flags) : MobStateShareBase(mob, stateId, flags) {}

protected:
    MobCombiIds m_ids28;
};
class MobShareStateCombiActivationBase : public MobStateShareBase {
public:
    MobShareStateCombiActivationBase(Mob* mob, int stateId, int flags)
        : MobStateShareBase(mob, stateId, flags), m_value28(0) {}

protected:
    int m_value28;
    MobCombiActivationIds m_ids2c;
};

class MobShareStateCombiStarterWait : public MobShareStateCombiStarterBase {
public:
    explicit MobShareStateCombiStarterWait(Mob* mob)
        : MobShareStateCombiStarterBase(mob, MOB_STATE_COMBI_STARTER_WAIT, -1), m_ptr30(nullptr), m_value38(0) {}
    void OnEnter() override;                  // [1] 0x140127aa0
    void OnExit() override;                   // [2] 0x1401275f0
    int OnUpdate(float dt) override;          // [3] 0x140127fd0

private:
    void* m_ptr30;
    int m_value38;
};
static_assert(sizeof(MobShareStateCombiStarterWait) == 0x40, "MobShareStateCombiStarterWait size");

class MobShareStateCombiStarterDamage : public MobShareStateCombiStarterBase {
public:
    explicit MobShareStateCombiStarterDamage(Mob* mob)
        : MobShareStateCombiStarterBase(mob, MOB_STATE_COMBI_STARTER_DAMAGE, -1), m_value30(0) {
        m_vec40.v = Eva::EmMathConst::vZero.v;
        m_vec50.v = Eva::EmMathConst::vZero.v;
        m_vec60.v = Eva::EmMathConst::vZero.v;
        m_vec70.v = Eva::EmMathConst::vZero.v;
        m_ptr80 = nullptr;
        m_ptr88 = nullptr;
    }
    void OnEnter() override;                  // [1] 0x140127660
    void OnExit() override;                   // [2] 0x140127560
    int OnUpdate(float dt) override;          // [3] 0x140127df0

private:
    int m_value30;
    Eva::EmVector m_vec40;
    Eva::EmVector m_vec50;
    Eva::EmVector m_vec60;
    Eva::EmVector m_vec70;
    void* m_ptr80;
    void* m_ptr88;
};
static_assert(sizeof(MobShareStateCombiStarterDamage) == 0x90, "MobShareStateCombiStarterDamage size");

class MobShareStateCombiActivationOwnerWaiting : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationOwnerWaiting(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING, -1), m_value38(0) {}
    void OnEnter() override;                  // [1] 0x140125790
    void OnExit() override;                   // [2] 0x140125310
    int OnUpdate(float dt) override;          // [3] 0x140125fd0

private:
    int m_value38;
};
static_assert(sizeof(MobShareStateCombiActivationOwnerWaiting) == 0x40, "MobShareStateCombiActivationOwnerWaiting size");

class MobShareStateCombiActivationOwner : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationOwner(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_OWNER, -1) {}
    void OnEnter() override;                  // [1] 0x140125580
    void OnExit() override;                   // [2] 0x1401251d0
    int OnUpdate(float dt) override;          // [3] 0x140125ef0
};
static_assert(sizeof(MobShareStateCombiActivationOwner) == 0x38, "MobShareStateCombiActivationOwner size");

class MobShareStateCombiActivationPartnerWaiting : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationPartnerWaiting(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING, -1), m_value38(0) {}
    void OnEnter() override;                  // [1] 0x1401259c0
    void OnExit() override;                   // [2] 0x140125310
    int OnUpdate(float dt) override;          // [3] 0x140125fd0

private:
    int m_value38;
};
static_assert(sizeof(MobShareStateCombiActivationPartnerWaiting) == 0x40, "MobShareStateCombiActivationPartnerWaiting size");

class MobShareStateCombiActivationPartner : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationPartner(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_PARTNER, -1) {}
    void OnEnter() override;                  // [1] 0x140125830
    void OnExit() override;                   // [2] 0x140125340
    int OnUpdate(float dt) override;          // [3] 0x140126020
};
static_assert(sizeof(MobShareStateCombiActivationPartner) == 0x38, "MobShareStateCombiActivationPartner size");

class MobShareStateCombiActivationTargetMoveTo : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationTargetMoveTo(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO, -1), m_vectors40(), m_value60(0), m_value64(1), m_value68(0) {}
    void OnEnter() override;                  // [1] 0x140125b70
    void OnExit() override;                   // [2] 0x140125400
    int OnUpdate(float dt) override;          // [3] 0x140126330

private:
    MobCombiMove m_vectors40;
    int m_value60;
    int m_value64;
    int m_value68;
};
static_assert(sizeof(MobShareStateCombiActivationTargetMoveTo) == 0x70, "MobShareStateCombiActivationTargetMoveTo size");

class MobShareStateCombiActivationTarget : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationTarget(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_TARGET, -1), m_value38(0) {}
    void OnEnter() override;                  // [1] 0x140125a30
    void OnExit() override;                   // [2] 0x1401253b0
    int OnUpdate(float dt) override;          // [3] 0x140126100

private:
    int m_value38;
};
static_assert(sizeof(MobShareStateCombiActivationTarget) == 0x40, "MobShareStateCombiActivationTarget size");

class MobShareStateCombiActivationBystander : public MobShareStateCombiActivationBase {
public:
    explicit MobShareStateCombiActivationBystander(Mob* mob)
        : MobShareStateCombiActivationBase(mob, MOB_STATE_COMBI_ACTIVATION_BYSTANDER, -1) {}
    void OnEnter() override;                  // [1] 0x1401254c0
    void OnExit() override;                   // [2] 0x1401251b0
    int OnUpdate(float dt) override;          // [3] 0x14001f590
};
static_assert(sizeof(MobShareStateCombiActivationBystander) == 0x38, "MobShareStateCombiActivationBystander size");

class MobStateNull : public IMobState {
public:
    explicit MobStateNull(Mob* mob) : IMobState(mob, MOB_STATE_NULL) {}
    int OnUpdate(float dt) override;
};
static_assert(sizeof(MobStateNull) == 0x20, "MobStateNull size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
