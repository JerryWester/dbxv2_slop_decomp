#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestMasterCategory (vtable dat_14110ab80; base QuestCateInterface). The category of the master (mentor
// training) quests; it keeps every interface default.
class QuestMasterCategory : public QuestCateInterface {
public:
    explicit QuestMasterCategory(int type);  // 0x1407c58b0

    // GUESS: name. Whether the sub-type is 150..155 (no direct callers).
    int IsMasterType() const;  // 0x1407c58d0
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
