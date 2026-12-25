#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestGambitCategory (vtable dat_14110a8e8; base QuestCateInterface).
// The category of the gambit quests: it remembers the boss cast of each team
// and, while the quest runs, shows messages of the quest for score and time
// (thresholds from the 0x182 table) and drives quest flags 2 and 4. Its
// deleting destructor folds into QuestBaseAreaCategory's.
// GUESS: names past the RTTI.
class QuestGambitCategory : public QuestCateInterface {
public:
    explicit QuestGambitCategory(int type);  // 0x1407c4a80
    ~QuestGambitCategory() override {}

    void vf03(void* owner, QuestCast* cast) override;  // 0x1407c4bc0: remember a boss
    void vf06(float delta) override;                   // 0x1407c4c30
    void vf14() override;                              // 0x1407c4c00: set quest flag 8
    virtual int IsBossOfTeam(int team);                // 0x1407c4ad0 (slot 18)
    virtual int GetBoss(int team);                     // 0x1407c4ab0 (slot 19)

protected:
    void ShowOnce(int message);  // 0x1407c4b80: shows a message of the quest once

    int m_bosses18[3];  // +0x18: per team, the boss cast's index (-1: none)
    unsigned int m_shown24;  // +0x24: bit per message already shown
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
