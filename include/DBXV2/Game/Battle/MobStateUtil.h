#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;
struct MobHitEntry;

// Where a direction lies, seen from a fighter (GUESS: names).
enum MobSide { kSideFront = 0, kSideBack = 1, kSideRight = 2, kSideLeft = 3 };

// A row of parts as sub_1407e9af0 reads it (GUESS: names).
struct MobPartRow {
    unsigned char m_pad00[0x3a];
    short m_first3a;
    unsigned char m_pad3c[0x04];
    short m_ids40[12];
    unsigned int m_flags58;  // bit 2: an id for each index, else they follow the first
};

// Small questions about a fighter, its state or its action that the battle code shares. In the game they
// are likely free functions; every one but those that say otherwise takes a null fighter (GUESS: names).
struct MobStateUtil {
    // The velocity and acceleration that the last hit throws the fighter with.
    static void CalcThrow(Mob* mob, Eva::EmVector* velocity, Eva::EmVector* accel);  // 0x14011e370
    static float CalcDamage(float attack, float amount, float defense);  // 0x14011f1f0, percent of the attack
    // `local` gets the direction as the fighter sees it, or is null.
    static int GetSide(const Mob* mob, const Eva::EmVector* dir, Eva::EmVector* local);  // 0x14011f210
    static Eva::EmVector GetStickDir(Mob* mob);                 // 0x14011f340, in the world; up without a fighter
    static Eva::EmVector GetJumpDir(Mob* mob, float minCos);    // 0x14011f410, turns to the target if it is close to that
    static void DirToAngles(const Eva::EmVector* dir, float* pitch, float* roll);  // 0x14011f7b0
    static int GuardsByItself(Mob* mob, int fromBehind);        // 0x14011f880
    static int IsIdle(const Mob* mob);                          // 0x14011f940
    static void SetYaw(Mob* mob, float yaw);                    // 0x14011f950, and turns the model
    static void SetPos(Mob* mob, const Eva::EmVector* pos);     // 0x14011fb00
    // Turns the sides a guard covers (bits 7 to 9) to where the hit comes from; 1 if one is behind.
    static int TurnGuardSides(unsigned int* flags, const Mob* mob, const Eva::EmVector* hitDir);  // 0x14011fb50
    static Mob* FindNearestAlly(const Mob* mob, int inBattle);  // 0x14011fe00
    static Mob* FindNearestEnemy(const Mob* mob);               // 0x14011ff30, of those it sees

    static int GetBacId(const Mob* mob);        // 0x140120030, not null
    static int GetSspSuccessAction(int bacId);  // 0x140120040
    static int GetSspFailAction(int bacId);     // 0x140120050
    static int GetSspLoopAction(int bacId);     // 0x140120060
    static const MobHitEntry* GetGuardedHit();  // 0x140120070
    static int GetAuraKind(const Mob* mob);     // 0x140120080, -1 without a form
    static int GetLinkedAction(const Mob* mob, int bacId);   // 0x140120120
    static int GetNeutralAction(const Mob* mob, int bacId);  // 0x140120140
    static int FormToStep(int form);            // 0x1401201a0, 1 to 3, 0 for none
    static int GetFormStep(const Mob* mob);     // 0x140120220
    static float GetKiPerFrame(const Mob* mob);       // 0x1401202c0, in training
    static float GetStaminaPerFrame(const Mob* mob);  // 0x140120330
    static float GetHealthPerFrame(const Mob* mob);   // 0x1401203a0
    static int GetTargetPos(Mob* mob, Eva::EmVector* pos);  // 0x140120410, 0 without a target
    static int IsSkillAction(const Mob* mob);   // 0x1401204f0, from 300 on

    // The skill that two fighters use together (states 0x46 to 0x4d).
    static int WasInCombiSkill(const Mob* mob);      // 0x140120500
    static int IsInCombiSkill(const Mob* mob);       // 0x140120520
    static int IsCombiOwner(const Mob* mob);         // 0x140120540
    static int IsCombiPartner(const Mob* mob);       // 0x140120560
    static int IsCombiAttacker(const Mob* mob);      // 0x140120580
    static int IsCombiTarget(const Mob* mob);        // 0x1401205b0
    static int IsInCombi(const Mob* mob);            // 0x1401205d0
    static int IsInCombiStart(const Mob* mob);       // 0x1401205f0
    static int IsCombiStarter(const Mob* mob);       // 0x140120610
    static int IsCombiStartTarget(const Mob* mob);   // 0x140120630

    static int IsDamageState(int state);        // 0x140120650
    static int IsNotDamageState(int state);     // 0x1401206d0
    static int CanRecover(const Mob* mob);      // 0x1401206f0
    static int IsFree(const Mob* mob);          // 0x140120790, uses no skill
    static int HidesTarget(Mob* mob);          // 0x1401207c0
    static int IsNotGuardState(int state);      // 0x140120830
    static int IsInForm40Or41(const Mob* mob);  // 0x140120850
    static int IsLargeModel(int model);         // 0x140120880, BRL, BUL or ZMD
    static int IsHitState(int state);           // 0x1401208d0
    static int IsInSight(Mob* mob, const Mob* other);       // 0x1401208e0
    static int IsMobIndex(unsigned int index);  // 0x140120b00
    static int IsCombiWith(Mob* mob, const Mob* other);     // 0x140120b10
    static int IsStaggerState(unsigned int state);  // 0x140120b90
    static int IsAirDamageState(int state);     // 0x140120bb0
    static int IsInLockSkill(const Mob* mob);   // 0x140120bd0
    static int IsTargetShown(Mob* mob);         // 0x140120bf0
    static int IsTurnedMove(const Mob* mob, int bacId);     // 0x140120ce0
    static int IsLinkedMove(const Mob* mob, int bacId);     // 0x140120d30
    static int IsPlainMove(const Mob* mob);     // 0x140120d90
    static int IsSkillState(int state);         // 0x140121000
    static int IsUsingSkill(const Mob* mob);    // 0x140121020
    static void Restart(Mob* mob);              // 0x140121040
    static int GetTurnedMove(int bacId);        // 0x140121120, -1 for none
    static void ReadVelocity(Mob* mob);         // 0x140121160
    static int GetPart(const MobPartRow* row, int index, int* id, int* place);  // 0x1401211c0

    // Inlined into the functions above.
    static Eva::EmVector StickDirInline(Mob* mob);
    static int IsCombiAttackerInline(const Mob* mob);
    static int HidesTargetInline(Mob* mob);
    static int IsSkillStateInline(int state);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
