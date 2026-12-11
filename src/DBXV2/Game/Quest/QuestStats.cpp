#include "Game/Quest/QuestStats.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

QuestStats::QuestStats()
    : m_monitor(0), m_unk30(0), m_vec38(0), m_unk50(0), m_vec58(0), m_unk70(0), m_vec78(0) {
}

QuestStats::~QuestStats() {
    m_unk30 = 0;
    m_vec38.clear();
    m_unk50 = 0;
    m_vec58.clear();
    m_unk70 = 0;
    m_vec78.clear();
    for (auto& slot : m_table.m_slots) {
        slot.a = 0;
        slot.b = 0;
        slot.c = 0;
    }
    std::vector<QuestStatsElem40>().swap(m_vec38);
    std::vector<QuestStatsElem44>().swap(m_vec58);
    std::vector<QuestStatsElemB4>().swap(m_vec78);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
