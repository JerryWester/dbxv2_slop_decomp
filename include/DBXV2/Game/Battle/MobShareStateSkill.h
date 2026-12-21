#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::ICbReject
// Vtable: 0x140f71ec0
// Base callback interface for rejecting active skill/cutscene locks registered
// with the global lock manager at 0x14157f970 (0x140212dc0).
// ---------------------------------------------------------------------------
class ICbReject {
public:
    virtual ~ICbReject() {}  // [0] 0x140133fb0 (deleting)
};
static_assert(sizeof(ICbReject) == 0x08, "ICbReject size");

template <class T>
class CbReject : public ICbReject {
public:
    typedef void (T::*CallbackFn)(int lockId);

    CbReject(T* owner, CallbackFn fn) : m_owner08(owner), m_fn10(fn) {}

    T* m_owner08;       // +0x08
    CallbackFn m_fn10;  // +0x10
};

struct SkillBcmEntryView;  // the BCM entry at Command+0xec0

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateSkill : MobStateShareBase
// Vtable: 0x140f6f340 (17 virtual slots: [0..15] from MobStateShareBase + [16])
// Size: 0x48 bytes
//
// Core fighter attack / melee combo / super / ultimate / evasive / awoken
// execution state (MOB_STATE_SKILL = 0x12):
// - OnEnter (0x140134100): assigns 16-bit skill sequence IDs (Mob+0x6674 /
//   +0x6676), dispatches the BCM entry at Command+0xec0 (or special BAC 0x108 /
//   0x1db / 0x1dc / forced Mob+0x22dc), deducts flat & percentage Ki (bcm+0x40/
//   +0x44 * maxKi), HP (bcm+0x42/+0x48 * curHp), and Stamina (bcm+0x54/+0x58 *
//   curStamina via Mob::vf79 +0x278, scaled by 0x140064fe0), carries over Jump
//   landing state from Mob+0x15e8, records skill telemetry on 0x14157f0b8, and
//   registers a CbReject<MobShareStateSkill> lock on 0x14157f970 if bcm+0x53!=0.
// - OnExit (0x140133ff0): cancels "FSA" shot (6, 0xaa) via Shot::Manager::
//   SetTimeScale, clears Mob+0x64 bit 6 & Mob+0x5c bit 4, unregisters reject
//   lock, stops dash aura unless transitioning to BoostDash (8), and resets
//   Mob+0x6674/+0x6676.
// - OnUpdate (0x140134a00): handles boss guard-break (0x16/0x1f), BCM cancels,
//   jump-attack landing anims (table 4/9/0xe), BAC 0x108/0x1db/0x1dc re-entry
//   into MOB_STATE_SKILL (0x12), directional mid-combo BAC Type-7 (0x204)
//   switching, and exit via CheckMovementOrIdle(0, 0).
// ---------------------------------------------------------------------------
class MobShareStateSkill : public MobStateShareBase {
public:
    explicit MobShareStateSkill(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SKILL, -1) {
        vf16();
    }

    void OnEnter() override;          // [1]  0x140134100
    void OnExit() override;           // [2]  0x140133ff0
    int OnUpdate(float dt) override;  // [3]  0x140134a00
    virtual void vf16();              // [16] 0x1401351d0 clears the members

    void OnRejectCallback(int lockId);  // 0x1401351f0

    static int IsRemoteSynced(Mob* mob);    // 0x140134960
    static int AssignSkillSeqId(Mob* mob);  // 0x140134990

private:
    void PlayLinkedAction(const SkillBcmEntryView* entry);  // 0x140134ff0
    void UpdatePitchInput();                                // 0x140135270

protected:
    int m_exitState28;       // +0x28 next MobStateId (8=BoostDash preserves aura on exit)
    int m_dashAuraActive2c;  // +0x2c 1 when carrying BoostDash aura into dash attack
    int m_jumpCarryActive30; // +0x30 1 when entered from MOB_STATE_JUMP (4)
    int m_jumpPhase34;       // +0x34 copied from MobShareStateJump+0x2c
    int m_jumpTableMode38;   // +0x38 copied from MobShareStateJump+0x30 (0->4, 1->9, 2->0xe)
    float m_jumpParam3c;     // +0x3c copied from MobShareStateJump+0x34
    int m_seqAssigned40;     // +0x40 1 once AssignSkillSeqId succeeded
    int m_rejectFlag44;      // +0x44 non-zero lock ID registered with 0x14157f970
};
static_assert(sizeof(MobShareStateSkill) == 0x48, "MobShareStateSkill size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
