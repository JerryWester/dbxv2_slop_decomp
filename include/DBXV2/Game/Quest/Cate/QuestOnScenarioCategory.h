#pragma once
#include "Game/Quest/Cate/QuestStoryCategory.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestOnScenarioCategory (vtable dat_14110ac48; base QuestStoryCategory). The category of the story-scenario quests;
// its slot 6 is QuestFriendshipCategory's (ICF).
class QuestOnScenarioCategory : public QuestStoryCategory {
public:
    explicit QuestOnScenarioCategory(int type);  // 0x1407c58f0
    ~QuestOnScenarioCategory() override {}

    void vf06(float delta) override { QuestStoryCategory::vf06(delta); }

    // GUESS: name. Whether the quest is sub-type 8 (callers in the menus).
    int IsType8() const;  // 0x1407c5970
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
