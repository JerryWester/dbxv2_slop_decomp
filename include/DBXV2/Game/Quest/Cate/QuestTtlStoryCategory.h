#pragma once
#include "Game/Quest/Cate/QuestStoryCategory.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestTtlStoryCategory (vtable dat_14110b588; base QuestStoryCategory). The category of the TTL story quests;
// its slot 6 is QuestTtlNoraCategory's (ICF).
class QuestTtlStoryCategory : public QuestStoryCategory {
public:
    explicit QuestTtlStoryCategory(int type);  // 0x1407c8800
    ~QuestTtlStoryCategory() override {}

    void vf06(float delta) override;  // ICF 0x1407c87c0
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
