#pragma once
#include "Game/Quest/Cate/QuestRaidCategory.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestRaidWCategory (vtable dat_14110b108; base QuestHighLevelCategory,
// not QuestRaidCategory, though it has the same layout). The second raid
// category: its boss spec comes from RaidWBossSpec, and the boss level it
// reports is scaled by how much of the boss's share the casts dealt.
// GUESS: names past the RTTI.
class QuestRaidWCategory : public QuestHighLevelCategory {
public:
    explicit QuestRaidWCategory(int type);  // 0x1407c6ce0
    ~QuestRaidWCategory() override {}

    void vf02() override;                              // 0x1407c6f50: fetch the boss spec
    void vf03(void* owner, QuestCast* cast) override;  // 0x1407c6fc0
    void vf04() override;                              // 0x1407c7020: apply the boss spec
    void vf06(float delta) override;                   // folds into QuestRaidCategory's 0x1407c6440
    void vf14() override;                              // 0x1407c7100: report the damage

protected:
    QuestRaidCategory::Damage m_damage38[14];  // +0x38
    float m_bossLevel188;                       // +0x188
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
