#include "Game/Quest/Cate/QuestTtlStoryCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The battle system's pause test.
struct TtlStoryBattleSystem {
    int IsPaused();  // sub_140156360
};
extern TtlStoryBattleSystem* g_1415681c0;

namespace Cate {

QuestTtlStoryCategory::QuestTtlStoryCategory(int type) : QuestStoryCategory(type) {
}

// ICF-folded with QuestTtlNoraCategory::vf06 (0x1407c87c0).
void QuestTtlStoryCategory::vf06(float delta) {
    if (g_1415681c0 != nullptr && !g_1415681c0->IsPaused()) {
        QuestStoryCategory::vf06(delta);
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
