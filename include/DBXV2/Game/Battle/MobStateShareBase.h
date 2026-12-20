#pragma once
#include <cstdint>
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;
class MobAction;

// ---------------------------------------------------------------------------
// Complete fighter state machine enum (0x00..0x55), recovered from the master
// state factory at 0x140118f20 in MobStateShareBase.
// ---------------------------------------------------------------------------
enum MobStateId {
    MOB_STATE_NULL                             = 0x00,  // MobStateNull
    MOB_STATE_FW                               = 0x01,  // MobShareStateFw (idle / hover)
    MOB_STATE_RUN                              = 0x02,  // MobShareStateRun (normal movement / flight)
    MOB_STATE_STEP                             = 0x03,  // MobShareStateStep (step / vanish step)
    MOB_STATE_JUMP                             = 0x04,  // MobShareStateJump (jump / ascend)
    MOB_STATE_RISE                             = 0x05,  // MobShareStateRise (air ascend)
    MOB_STATE_FALL                             = 0x06,  // MobShareStateFall (fall / descend)
    MOB_STATE_SUITE_HEIGHT                     = 0x07,  // MobShareStateSuiteHeight (descend to target height)
    MOB_STATE_BOOST_DASH                       = 0x08,  // MobShareStateBoostDash (boost dash)
    MOB_STATE_GUARD                            = 0x09,  // MobShareStateGuard (guard)
    MOB_STATE_DODGE                            = 0x0a,  // MobShareStateDodge (auto-dodge / UI / giant)
    MOB_STATE_GUARD_DASH                       = 0x0b,  // MobShareStateGuardDash
    MOB_STATE_GUARD_RUN                        = 0x0c,  // MobShareStateGuardRun
    MOB_STATE_SHOOTING_FW                      = 0x0d,  // MobShareStateShootingFw (ki blast idle)
    MOB_STATE_BOUND                            = 0x0e,  // MobShareStateBound (ground bounce)
    MOB_STATE_DOWN                             = 0x0f,  // MobShareStateDown (knockdown)
    MOB_STATE_WAKEUP                           = 0x10,  // MobShareStateWakeup
    MOB_STATE_DOWN_RECOVERY                    = 0x11,  // MobShareStateDownRecovery
    MOB_STATE_SKILL                            = 0x12,  // MobShareStateSkill (attack / super / ultimate / evasive)
    MOB_STATE_DAMAGE                           = 0x13,  // MobShareStateDamage (standing hitstun)
    MOB_STATE_DAMAGE_AIR                       = 0x14,  // MobShareStateDamageAir (airborne hitstun)
    MOB_STATE_DAMAGE_GUARD                     = 0x15,  // MobShareStateDamageGuard (blockstun)
    MOB_STATE_GUARD_BREAK                      = 0x16,  // MobShareStateGuardBreak (stamina break)
    MOB_STATE_YOROKE_DAMAGE                    = 0x17,  // MobShareStateYorokeDamage (stagger)
    MOB_STATE_RECEIVE                          = 0x18,  // MobShareStateReceive
    MOB_STATE_SWAY                             = 0x19,  // MobShareStateSway
    MOB_STATE_SWAY_SKILL                       = 0x1a,  // MobShareStateSwaySkill
    MOB_STATE_SWAY_GKS                         = 0x1b,  // MobShareStateSwayGKS
    MOB_STATE_SWAY_FOK                         = 0x1c,  // MobShareStateSwayFOK
    MOB_STATE_SWAY_AVATER                      = 0x1d,  // MobShareStateSwayAvater
    MOB_STATE_INVINCIBLE_SWAY                  = 0x1e,  // MobShareStateInvincibleSway
    MOB_STATE_FLOAT_DOWN                       = 0x1f,  // MobShareStateFloatDown
    MOB_STATE_BLOW_DOWN                        = 0x20,  // MobShareStateBlowDown (knockback launch)
    MOB_STATE_SPIN_DOWN                        = 0x21,  // MobShareStateSpinDown
    MOB_STATE_WALL_DOWN                        = 0x22,  // MobShareStateWallDown (wall splat)
    MOB_STATE_KUZURE_DOWN                      = 0x23,  // MobShareStateKuzureDown (collapse)
    MOB_STATE_SQUASH_DOWN                      = 0x24,  // MobShareStateSquashDown
    MOB_STATE_LARGE_SHOT_DAMAGE                = 0x25,  // MobShareStateLargeShotDamage
    MOB_STATE_STUN                             = 0x26,  // MobShareStateStun
    MOB_STATE_TAIYOU                           = 0x27,  // MobShareStateTaiyou (Solar Flare blind)
    MOB_STATE_SHOCK_DAMAGE                     = 0x28,  // MobShareStateShockDamage
    MOB_STATE_SLEEP_DAMAGE                     = 0x29,  // MobShareStateSleepDamage
    MOB_STATE_PARALYSIS_DAMAGE                 = 0x2a,  // MobShareStateParalysisDamage
    MOB_STATE_STOP_DAMAGE                      = 0x2b,  // MobShareStateStopDamage
    MOB_STATE_TIME_STOP_DAMAGE                 = 0x2c,  // MobShareStateTimeStopDamage
    MOB_STATE_TIME_STOP_DAMAGE_RELEASE         = 0x2d,  // MobShareStateTimeStopDamageRelease
    MOB_STATE_CMN_REACTION                     = 0x2e,  // MobShareStateCmnReaction
    MOB_STATE_PROVOCATION                      = 0x2f,  // MobShareStateProvocation
    MOB_STATE_HYPNO_PREV                       = 0x30,  // MobShareStateHypnoPrev
    MOB_STATE_HYPNO                            = 0x31,  // MobShareStateHypno
    MOB_STATE_HYPNO_RECOVERY                   = 0x32,  // MobShareStateHypnoRecovery
    MOB_STATE_LOCK_SKILL                       = 0x33,  // MobShareStateLockSkill
    MOB_STATE_LOCK_SKILL_DAMAGE                = 0x34,  // MobShareStateLockSkillDamage
    MOB_STATE_WAIT_SSP                         = 0x35,  // MobShareStateWaitSsp
    MOB_STATE_TAG_JOIN                         = 0x36,  // MobShareStateTagJoin
    MOB_STATE_ULT_COMB                         = 0x37,  // MobShareStateUltComb
    MOB_STATE_ULT_COMB_KURAI                   = 0x38,  // MobShareStateUltCombKurai
    MOB_STATE_HIRAMEKI                         = 0x39,  // MobShareStateHirameki
    MOB_STATE_EVENT                            = 0x3b,  // MobShareStateEvent
    MOB_STATE_REBIRTH                          = 0x3c,  // MobShareStateRebirth
    MOB_STATE_DEAD                             = 0x3d,  // MobShareStateDead
    MOB_STATE_RECOVERY                         = 0x3e,  // MobShareStateRecovery
    MOB_STATE_JUST_GUARD                       = 0x3f,  // MobShareStateJustGuard (perfect block)
    MOB_STATE_JUST_GUARD_DAMAGE                = 0x40,  // MobShareStateJustGuardDamage
    MOB_STATE_DOKABAKI                         = 0x41,  // MobShareStateDokabaki (clash)
    MOB_STATE_USE_ITEM                         = 0x42,  // MobShareStateUseItem
    MOB_STATE_EX_SKILL_DM2_BRG                 = 0x43,  // MobShareStateExSkillDm2Brg
    MOB_STATE_EX_SKILL_DM2_BBL                 = 0x44,  // MobShareStateExSkillDm2Bbl
    MOB_STATE_EX_SKILL_DM2_WARP                = 0x45,  // MobShareStateExSkillDm2Warp
    MOB_STATE_COMBI_STARTER_WAIT               = 0x46,  // MobShareStateCombiStarterWait
    MOB_STATE_COMBI_STARTER_DAMAGE             = 0x47,  // MobShareStateCombiStarterDamage
    MOB_STATE_COMBI_ACTIVATION_OWNER_WAITING   = 0x48,  // MobShareStateCombiActivationOwnerWaiting
    MOB_STATE_COMBI_ACTIVATION_OWNER           = 0x49,  // MobShareStateCombiActivationOwner
    MOB_STATE_COMBI_ACTIVATION_PARTNER_WAITING = 0x4a,  // MobShareStateCombiActivationPartnerWaiting
    MOB_STATE_COMBI_ACTIVATION_PARTNER         = 0x4b,  // MobShareStateCombiActivationPartner
    MOB_STATE_COMBI_ACTIVATION_TARGET_MOVE_TO  = 0x4c,  // MobShareStateCombiActivationTargetMoveTo
    MOB_STATE_COMBI_ACTIVATION_TARGET          = 0x4d,  // MobShareStateCombiActivationTarget
    MOB_STATE_COMBI_ACTIVATION_BYSTANDER       = 0x4e,  // MobShareStateCombiActivationBystander
    MOB_STATE_OVERLIMIT                        = 0x4f,  // MobSharedStateOverlimit (Limit Burst)
    MOB_STATE_FLASH_REVIVE                     = 0x50,  // MobSharedStateFlashRevive (Flash Revive)
    MOB_STATE_PLAYER_RAID_HYPNO                = 0x51,  // MobShareStatePlayerRaidHypno
    MOB_STATE_PLAYER_RAID_HYPNO_RECOVERY       = 0x52,  // MobShareStatePlayerRaidHypnoRecovery
    MOB_STATE_STAGE_RETURNING_PREPARE          = 0x53,  // MobShareStateStageReturningPrepare
    MOB_STATE_STAGE_RETURNING_RECOVERY         = 0x54,  // MobShareStateStageReturningRecovery
    MOB_STATE_USE_ITEM_ZENOH                   = 0x55   // MobShareStateUseItemZenoh
};

// ---------------------------------------------------------------------------
// XG::Game::Battle::IMobState
// Base interface for all fighter state machine states (vtable slot 0 = dtor
// 0x1400bcfc0, 7 virtual slots total: vf00..vf06).
// ---------------------------------------------------------------------------
class IMobState {
public:
    IMobState(Mob* mob, int stateId) : m_mob08(mob), m_active10(0), m_stateId18(stateId) {}
    virtual ~IMobState() {}               // [0] 0x1400bcfc0
    virtual void OnEnter();               // [1]
    virtual void OnExit();                // [2] 0x1400bd2c0
    virtual int OnUpdate(float dt) = 0;   // [3] _purecall (returns next MobStateId or 0)
    virtual void OnPostUpdate(float dt);  // [4] 0x14001f580
    virtual float GetElapsedTime();       // [5] 0x1400bd2f0
    virtual float vf06();                 // [6] 0x1400ba9f0

    Mob* m_mob08;         // +0x08 owning fighter Mob*
    union {
        uint64_t m_active10;  // +0x10 OnEnter (0x14011b7f0) writes both fields at once
        struct {
            int m_entered10;       // +0x10 set to 1
            float m_stateTimer14;  // +0x14 seconds in the state, cleared
        };
    };
    int m_stateId18;      // +0x18 MobStateId
    int m_pad1c;          // +0x1c
};
static_assert(sizeof(IMobState) == 0x20, "IMobState size");

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobStateShareBase : IMobState
// Vtable: 0x140f6e638 (16 virtual slots: [0..6] from IMobState + [7..15])
// Size: 0x28 bytes
//
// Shared base class for all 75+ MobShareState* fighter states. Provides:
// - Ground vs airborne BAC action ID selection (vf07..vf15)
// - Shared input/cancel/movement/guard/boost-dash/limit-burst/flash-revive
//   transition predicates (`CheckCancelTransition`, `CheckMovementTransition`)
// - Lock-on target distance queries and yaw/pitch facing helpers
// ---------------------------------------------------------------------------
class MobStateShareBase : public IMobState {
public:
    MobStateShareBase(Mob* mob, int stateId, int flags);  // 0x1401184f0

    // Makes the state object for a MobStateId. The fighter's action mapper may
    // supply its own; unknown ids give MobStateNull.
    static IMobState* Create(int stateId, Mob* mob);  // 0x140118f20

    void OnEnter() override;              // [1]  0x14011b7f0
    virtual int IsAirborne();             // [7]  0x14011af30
    virtual int GetIdleBacId();           // [8]  0x14011b080 (0x02 ground / 0x03 air)
    virtual int GetRunStartBacId();       // [9]  0x14011b0e0 (0x0d ground / 0x0e air)
    virtual int GetRunLoopBacId();        // [10] 0x14011b0b0 (0x0f ground / 0x10 air)
    virtual int GetRunStopBacId();        // [11] 0x14011b110 (0x11 ground / 0x12 air)
    virtual int GetDashBacId();           // [12] 0x14011b140 (0x13 ground / 0x14 air)
    virtual int GetGuardStartBacId();     // [13] 0x14011aff0 (0x36/0x39 or 0x2c2/0x2c3)
    virtual int GetGuardLoopBacId();      // [14] 0x14011afa0 (0x37 ground / 0x3a air)
    virtual int GetGuardEndBacId();       // [15] 0x14011af50 (0x38 ground / 0x3b air)

    // Shared fighter state transition predicates & helpers.
    int CanEnterBoostDash();              // 0x140118640
    int CanEnterAction();                 // 0x140118700
    int CanEnterFall();                   // 0x140118760
    int CanEnterFlashRevive();            // 0x1401187f0
    int CanEnterGuard();                  // 0x140118940
    int CanEnterJumpHeld();               // 0x1401189f0
    int CanEnterJumpPressed();            // 0x140118ab0
    int IsStickTilted(float threshold);   // 0x140118b70
    int CanEnterOverlimit();              // 0x140118b90
    int IsStickTiltedRun();               // 0x140118c20 (threshold 0.6f)
    MobAction* GetMobAction();            // 0x14011af20

    // Master BCM cancel-window and movement-state transition evaluators.
    int CheckCancelTransition();                                           // 0x14011b170
    int CheckMovementTransition(int checkCurrent, int allowHeld, int skipRise); // 0x14011b510
    int CheckMovementOrIdle(int checkCurrent, int allowHeld);              // 0x14011b7b0

    // Lock-on target range and orientation helpers.
    int IsTargetBeyondDistSq(float distSq);  // 0x14011b840 (default 25.0f if < 0)
    int IsTargetWithinDistSq(float distSq);  // 0x14011b9f0 (default 25.0f if < 0)
    void FaceTarget(int setPitch, int setYaw); // 0x14011bba0
    void FaceTargetPitchOnly();              // 0x14011be70
    void SetPosition(const Eva::EmVector& pos); // 0x14011c070

    // Jump movement helpers (GUESS: names).
    int CheckJumpLanding(int fromAir, float startY);         // 0x14011c120
    int IsJumpMoving();                                      // 0x14011c190
    Eva::EmVector GetJumpAccel();                            // 0x14011c200
    int GetActionTableId(int arg1, int arg2);                // 0x14011c230
    int GetActionGroupOffset();                              // 0x14011c240
    Eva::EmVector GetJumpVelocity(float time);               // 0x14011c250
    void MoveJump(float dt, float time, int fromAir, float startY);  // 0x14011c360

protected:
    int CanEnterJumpBlock();              // 0x14011c310

    int m_stateFlags20;                   // +0x20 state awoken/cancel flags passed to Awoken3BE0 (-1 default)
    int m_jumpHoldLatch24;                // +0x24 prevents immediate jump re-trigger while held
};
static_assert(sizeof(MobStateShareBase) == 0x28, "MobStateShareBase size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
