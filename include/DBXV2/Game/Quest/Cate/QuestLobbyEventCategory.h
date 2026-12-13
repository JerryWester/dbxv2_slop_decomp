#pragma once
#include "Game/Quest/QuestCateInterface.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestLobbyEventCategory (vtable dat_14110aae0; base
// QuestCateInterface). The category of the lobby event quests; its slot 15
// grants the quest's resistance-point reward.
class QuestLobbyEventCategory : public QuestCateInterface {
public:
    explicit QuestLobbyEventCategory(int type);  // 0x1407c5710

    int vf15() override;  // 0x1407c5730: grant the reward
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
