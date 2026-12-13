#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestQuestCategory (vtable dat_14110ae78; base QuestCateInterface). The category of the ordinary parallel
// quests; it keeps every interface default.
class QuestQuestCategory : public QuestCateInterface {
public:
    explicit QuestQuestCategory(int type);  // 0x1407c5db0
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
