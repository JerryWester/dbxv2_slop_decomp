#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestTtlFreeCategory (vtable dat_14110b408; base QuestCateInterface). The category of the TTL free quests
// outside the story; it keeps every interface default.
class QuestTtlFreeCategory : public QuestCateInterface {
public:
    explicit QuestTtlFreeCategory(int type);  // 0x1407c8710
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
