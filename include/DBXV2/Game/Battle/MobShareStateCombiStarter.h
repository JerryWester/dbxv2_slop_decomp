#pragma once
#include <cstdint>
#include "Eva/EmMath.h"
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// Mob indices of the two fighters of a combination starter, -1 when unset.
struct MobCombiIds {
    MobCombiIds() : m_owner00(-1), m_target04(-1) {}
    int m_owner00;
    int m_target04;
};

// Base of the states a combination attack begins with: the owner waits for a
// partner while the target flies away.
class MobShareStateCombiStarterBase : public MobStateShareBase {
public:
    MobShareStateCombiStarterBase(Mob* mob, int stateId, int flags) : MobStateShareBase(mob, stateId, flags) {}

protected:
    int ShouldLeave();                        // 0x140127b00
    __forceinline void KeepPlayers();

    MobCombiIds m_ids28;
};

// The owner, waiting for a partner to join in.
class MobShareStateCombiStarterWait : public MobShareStateCombiStarterBase {
public:
    explicit MobShareStateCombiStarterWait(Mob* mob)
        : MobShareStateCombiStarterBase(mob, MOB_STATE_COMBI_STARTER_WAIT, -1), m_unk30(0), m_isLeaving34(0), m_fromSkill38(0) {}
    void OnEnter() override;                  // [1] 0x140127aa0
    void OnExit() override;                   // [2] 0x1401275f0
    int OnUpdate(float dt) override;          // [3] 0x140127fd0

private:
    int m_unk30;
    int m_isLeaving34;
    int m_fromSkill38;                        // +0x38 entered from the skill state
};
static_assert(sizeof(MobShareStateCombiStarterWait) == 0x40, "MobShareStateCombiStarterWait size");

// The target, launched by the starter.
class MobShareStateCombiStarterDamage : public MobShareStateCombiStarterBase {
public:
    explicit MobShareStateCombiStarterDamage(Mob* mob)
        : MobShareStateCombiStarterBase(mob, MOB_STATE_COMBI_STARTER_DAMAGE, -1), m_ceilingClamped30(0) {
        m_ceilingVel40.v = Eva::EmMathConst::vZero.v;
        m_ceilingDisp50.v = Eva::EmMathConst::vZero.v;
        m_floatAccel60.v = Eva::EmMathConst::vZero.v;
        m_launchAccel70.v = Eva::EmMathConst::vZero.v;
        m_remoteGroundGrace80 = 0;
        m_facingApplied84 = 0;
        m_framesLeft88 = 0.0f;
        m_frames8c = 0.0f;
    }
    void OnEnter() override;                  // [1] 0x140127660
    void OnExit() override;                   // [2] 0x140127560
    int OnUpdate(float dt) override;          // [3] 0x140127df0

private:
    void CalcLaunch(Eva::EmVector* outVelocity, Eva::EmVector* outAccel);  // 0x140126780
    void PlayHitEffects(Mob* attacker, int play);                          // 0x140127bc0
    int UpdateMotion(float dt);                                            // 0x140128120
    void UpdateHud();                                                      // 0x140128460

    int m_ceilingClamped30;                   // +0x30 held under the ceiling
    Eva::EmVector m_ceilingVel40;             // +0x40 velocity kept while clamped
    Eva::EmVector m_ceilingDisp50;            // +0x50 height kept while clamped
    Eva::EmVector m_floatAccel60;             // +0x60 acceleration while a partner can join
    Eva::EmVector m_launchAccel70;            // +0x70 acceleration afterwards
    int m_remoteGroundGrace80;                // +0x80 16.16 frames before a remote fighter may land
    int m_facingApplied84;                    // +0x84
    float m_framesLeft88;                     // +0x88 frames left for a partner to join
    float m_frames8c;                         // +0x8c frames at the start
};
static_assert(sizeof(MobShareStateCombiStarterDamage) == 0x90, "MobShareStateCombiStarterDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
