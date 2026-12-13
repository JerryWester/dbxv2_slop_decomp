#include "Game/Quest/Cate/QuestFriendshipCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestFriendshipCategory::QuestFriendshipCategory(int type) : QuestStoryCategory(type) {
}

void QuestFriendshipCategory::vf06(float delta) {
    QuestStoryCategory::vf06(delta);
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
