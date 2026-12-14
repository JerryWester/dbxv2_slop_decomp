#pragma once
#include "Game/Quest/Cate/QuestHighLevelCategory.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestRaidCategory (vtable dat_14110af68; base QuestHighLevelCategory).
// The category of the raid quests: on top of the high-level boss handling it
// gives the raid boss its server-side spec (level and damage cap) and, at the
// end, reports each cast's damage and the boss's level. QuestRaidWCategory has
// the same layout. GUESS: names past the RTTI.
class QuestRaidCategory : public QuestHighLevelCategory {
public:
    // GUESS: names. The damage reported for one cast.
    struct Damage {
        Damage() : m_active(0), m_id(-1), m_amount(0.0f) {}

        int m_active;
        long long m_id;
        float m_amount;
    };

    explicit QuestRaidCategory(int type);  // 0x1407c5dd0
    ~QuestRaidCategory() override {}

    void vf02() override;                              // 0x1407c5f90: fetch the boss spec
    void vf03(void* owner, QuestCast* cast) override;  // 0x1407c6000
    void vf04() override;                              // 0x1407c6050: apply the boss spec
    void vf06(float delta) override;                   // 0x1407c6440
    void vf14() override;                              // 0x1407c6130: report the damage

protected:
    Damage m_damage38[14];  // +0x38
    float m_bossLevel188;   // +0x188
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
