#include "Game/Quest/SubjugationRaidInfo.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

SubjugationRaidInfo::SubjugationRaidInfo() {
}

void SubjugationRaidInfo::Set(long long raid, long long boss, int level) {
    m_active08 = 1;
    m_boss18 = boss;
    m_raid10 = raid;
    m_level20 = level;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
