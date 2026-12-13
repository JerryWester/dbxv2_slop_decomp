#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestCharengeCategory (vtable dat_14110a788; base QuestCateInterface).
// The category of the challenge quests: its frame update tracks how long the
// player stays idle and how many combos in a row it lands, and sends a notice
// for each. GUESS: names.
class QuestCharengeCategory : public QuestCateInterface {
public:
    explicit QuestCharengeCategory(int type);  // 0x1407c47f0

    void vf06(float delta) override;  // 0x1407c4820

    // Whether the quest is sub-type 15 (called by EventCastPlayer).
    int IsType15() const;  // 0x1407c4810

    // The index of the current GBB quest's challenge (SCR, CCR, STH, BUH, FSS)
    // after its "BAQ_" prefix, or -1 (called by BattleNormal).
    static int FindChallengeIndex();  // 0x1407c4610

protected:
    float m_idleTime18;  // +0x18, in frames
    int m_combos1c;      // +0x1c
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
