#pragma once
#include "Game/Quest/Cate/QuestStoryCategory.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestFriendshipCategory (vtable dat_14110a848; base QuestStoryCategory). The category of the friendship (mentor) quests.
class QuestFriendshipCategory : public QuestStoryCategory {
public:
    explicit QuestFriendshipCategory(int type);  // 0x1407c49f0
    ~QuestFriendshipCategory() override {}

    void vf06(float delta) override;  // 0x1407c4a70
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
