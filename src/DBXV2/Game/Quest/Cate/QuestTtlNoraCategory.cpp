#include "Game/Quest/Cate/QuestTtlNoraCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The battle system's pause test.
struct TtlNoraBattleSystem {
    int IsPaused();  // sub_140156360
};
extern TtlNoraBattleSystem* g_1415681c0;

namespace Cate {

QuestTtlNoraCategory::QuestTtlNoraCategory(int type) : QuestStoryCategory(type) {
}

int QuestTtlNoraCategory::IsLowType() const {
    return static_cast<unsigned int>(m_type10) <= 15;
}

void QuestTtlNoraCategory::vf06(float delta) {
    if (g_1415681c0 != nullptr && !g_1415681c0->IsPaused()) {
        QuestStoryCategory::vf06(delta);
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
