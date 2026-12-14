#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestStoryCategory (vtable dat_14110b258): the category of the story
// quests, and the base of the Friendship, OnScenario, TtlNora and TtlStory
// categories. GUESS: slot names.
class QuestStoryCategory : public QuestCateInterface {
public:
    explicit QuestStoryCategory(int type);  // 0x1407c7db0
    ~QuestStoryCategory() override;         // 0x1407c7dd0

    void vf05() override;  // 0x1407c7e20: scale the enemies to the player's level
    void vf06(float delta) override;  // 0x1407c7e50: show or hide the players' quest HUD
    void vf17() override;  // 0x1407c7de0: start the subjugation raid of sub-types 0x60/0x61

protected:
    void ScaleEnemiesToLevel();  // 0x1407c7fc0
    void StartSubjugationRaid(int first, int second);  // 0x1407c8220
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
