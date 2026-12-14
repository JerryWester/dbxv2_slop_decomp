#pragma once
#include "Game/Quest/RaidBossSpec.h"

#include <vector>

namespace XG {
namespace Game {
namespace Quest {

// RTTI RaidWBossSpec (vtable dat_14110b228). RaidBossSpec for the second raid
// kind (QuestRaidWCategory): the same stage selection over its own raid
// tables, but several casts can share the boss, so it keeps all of them.
// GUESS: names past the RTTI.
class RaidWBossSpec {
public:
    RaidWBossSpec();  // 0x1407c7440
    virtual ~RaidWBossSpec() {}  // deleting destructor 0x1407c74a0

    // 0x1407c7990: total and dealt damage, the boss's base hit points, the
    // difficulty.
    void Setup(unsigned long long total, unsigned long long dealt, unsigned int hp, bool hard);
    int ApplyToBoss(RaidQuestCast* cast);  // 0x1407c74f0
    int ApplyToMob(RaidQuestCast* cast);   // 0x1407c7770

protected:
    void SelectStage(unsigned int hp, unsigned int table);  // 0x1407c7a00

public:
    int m_ready08;
    unsigned long long m_total10;
    unsigned long long m_dealt18;
    unsigned int m_hp20;
    bool m_hard24;
    float m_damageLimit28;  // the stage's hit points
    float m_level2c;
    int m_stage30;
    float m_scale34;
    int m_unknown38;
    std::vector<RaidQuestCast*> m_casts40;  // the casts sharing the boss
    RaidStage* m_stage58;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
