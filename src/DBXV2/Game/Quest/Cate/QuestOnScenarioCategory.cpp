#include "Game/Quest/Cate/QuestOnScenarioCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestOnScenarioCategory::QuestOnScenarioCategory(int type) : QuestStoryCategory(type) {
}

int QuestOnScenarioCategory::IsType8() const {
    return m_type10 == 8;
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
