#include "Game/Quest/EventTable.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

EventTable::~EventTable() {
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        m_entries[i].Finalize();
    }
    m_entries.clear();
    m_unk50 = 0;
    m_unk30.Clear();
    m_vec38.clear();
    m_unk0c = -1;
    m_unk10 = -1;
    std::vector<EventTableEntry>().swap(m_entries);
    std::vector<int>().swap(m_vec38);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
