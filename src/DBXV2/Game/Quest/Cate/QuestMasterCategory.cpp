#include "Game/Quest/Cate/QuestMasterCategory.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestMasterCategory::QuestMasterCategory(int type) : QuestCateInterface(type) {
}

int QuestMasterCategory::IsMasterType() const {
    switch (m_type10) {
    case 150:
    case 151:
    case 152:
    case 153:
    case 154:
    case 155:
        return 1;
    }
    return 0;
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
