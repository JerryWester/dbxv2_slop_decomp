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

class MobStateNull : public IMobState {
public:
    explicit MobStateNull(Mob* mob) : IMobState(mob, MOB_STATE_NULL) {}
    int OnUpdate(float dt) override;
};
static_assert(sizeof(MobStateNull) == 0x20, "MobStateNull size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
