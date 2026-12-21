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

class MobShareStateTagJoin : public MobStateShareBase {
public:
    explicit MobShareStateTagJoin(Mob* mob) : MobStateShareBase(mob, MOB_STATE_TAG_JOIN, -1) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x14001fa10
};
static_assert(sizeof(MobShareStateTagJoin) == 0x28, "MobShareStateTagJoin size");

class MobShareStateUltCombKurai : public MobStateShareBase {
public:
    explicit MobShareStateUltCombKurai(Mob* mob) : MobStateShareBase(mob, MOB_STATE_ULT_COMB_KURAI, -1) {}
    void OnEnter() override;                  // [1] 0x140130100
    int OnUpdate(float dt) override;          // [3] 0x140139980
};
static_assert(sizeof(MobShareStateUltCombKurai) == 0x28, "MobShareStateUltCombKurai size");

// Ids shared by the states of a combination attack, -1 when unset (GUESS).
struct MobCombiIds {
    MobCombiIds() : m_id00(-1), m_id04(-1) {}
    int m_id00;
    int m_id04;
};
class MobShareStateCombiStarterBase : public MobStateShareBase {
public:
    MobShareStateCombiStarterBase(Mob* mob, int stateId, int flags) : MobStateShareBase(mob, stateId, flags) {}

protected:
    MobCombiIds m_ids28;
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

class MobStateNull : public IMobState {
public:
    explicit MobStateNull(Mob* mob) : IMobState(mob, MOB_STATE_NULL) {}
    int OnUpdate(float dt) override;
};
static_assert(sizeof(MobStateNull) == 0x20, "MobStateNull size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
