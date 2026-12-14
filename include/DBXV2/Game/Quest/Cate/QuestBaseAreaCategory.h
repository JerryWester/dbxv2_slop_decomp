#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestBaseAreaCategory (vtable dat_14110a6e0): the category of the
// base-area (lobby) quests; it keeps every default of QuestCateInterface.
class QuestBaseAreaCategory : public QuestCateInterface {
public:
    explicit QuestBaseAreaCategory(int type);  // 0x1407c45b0
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
