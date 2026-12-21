#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateLockSkill : public MobStateShareBase {
public:
    explicit MobShareStateLockSkill(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_LOCK_SKILL, -1), m_janembaSkill28(0) {}
    void OnEnter() override;                  // [1] 0x140130330
    void OnExit() override;                   // [2] 0x1401302d0
    int OnUpdate(float dt) override;          // [3] 0x1401306e0

private:
    int m_janembaSkill28;  // +0x28 (GUESS: name)
};
static_assert(sizeof(MobShareStateLockSkill) == 0x30, "MobShareStateLockSkill size");

class MobShareStateLockSkillDamage : public MobStateShareBase {
public:
    explicit MobShareStateLockSkillDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_LOCK_SKILL_DAMAGE, -1), m_stunSet28(0), m_stunApplied2c(0), m_janembaSkill30(0) {
        m_startDir40.v = Eva::EmMathConst::vZero.v;
        m_released50 = 0;
        m_time54 = 0.0f;
    }
    void OnEnter() override;                  // [1] 0x140130490
    void OnExit() override;                   // [2] 0x1401302e0
    int OnUpdate(float dt) override;          // [3] 0x140130d10

private:
    int m_stunSet28;             // +0x28 default stun time stored
    int m_stunApplied2c;         // +0x2c stun time of the linked action stored
    int m_janembaSkill30;        // +0x30
    Eva::EmVector m_startDir40;  // +0x40 facing direction restored on exit
    int m_released50;            // +0x50 free again: nothing to restore on exit
    float m_time54;              // +0x54 frames in the state
};
static_assert(sizeof(MobShareStateLockSkillDamage) == 0x60, "MobShareStateLockSkillDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
