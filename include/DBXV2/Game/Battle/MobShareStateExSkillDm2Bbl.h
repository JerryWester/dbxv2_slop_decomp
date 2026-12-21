#pragma once
#include <list>
#include "Eva/EmRandom.h"
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

namespace Shot { class Actor; }

struct MobDm2BblItem {
    int m_index00;
    Shot::Actor* m_shot08;
    int m_occupied10;  // the fighter hides in this one
};

// DM2 is GUESSED to be Demigra's second form (the skills of a boss fight).
class MobShareStateExSkillDm2Bbl : public MobStateShareBase {
public:
    explicit MobShareStateExSkillDm2Bbl(Mob* mob) : MobStateShareBase(mob, MOB_STATE_EX_SKILL_DM2_BBL, -1) {}
    ~MobShareStateExSkillDm2Bbl() override {}
    void OnEnter() override;                  // [1] 0x14012a0e0
    void OnExit() override;                   // [2] 0x14012a040
    int OnUpdate(float dt) override;          // [3] 0x14012ac70

private:
    Eva::EmRandom m_random28;
    std::list<MobDm2BblItem> m_bubbles38;
};
static_assert(sizeof(MobShareStateExSkillDm2Bbl) == 0x48, "MobShareStateExSkillDm2Bbl size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
