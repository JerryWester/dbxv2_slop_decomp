#pragma once
#include "Game/Quest/Cate/QuestStoryCategory.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

// RTTI QuestTtlNoraCategory (vtable dat_14110b4c8; base QuestStoryCategory). The category of the TTL (Time Patrol) free
// quests; slot 6 is ICF-shared with QuestTtlStoryCategory.
class QuestTtlNoraCategory : public QuestStoryCategory {
public:
    explicit QuestTtlNoraCategory(int type);  // 0x1407c8730
    ~QuestTtlNoraCategory() override {}

    void vf06(float delta) override;  // 0x1407c87c0

    // GUESS: name. Whether the sub-type is at most 15.
    int IsLowType() const;  // 0x1407c87b0
};

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
