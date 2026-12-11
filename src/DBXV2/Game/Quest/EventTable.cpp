#include "Game/Quest/EventTable.h"
#include "XG/Heap.h"

// Instantiation boundaries observed in the target: the destructor calls the
// separate ~vector<EventTableEntry> (0x1407f6340, itself calling _Tidy at
// 0x1407f6e10) at both destruction sites, and the copy constructor calls the
// vector<int> copy constructor emitted by another TU (0x1402fc450).
extern template std::vector<XG::Game::Quest::EventTableEntry>::~vector();
extern template std::vector<int>::vector(const std::vector<int>&);

namespace XG {
namespace Game {
namespace Quest {

// Memberwise copy: the stateless +0x30 member and the +0x14 padding copy nothing.
EventTable::EventTable(const EventTable& other) = default;

EventTable::EventTable(int id)
    : m_unk08(id), m_unk0c(-1), m_unk10(-1), m_entries(), m_unk30(), m_vec38(), m_unk50(0) {}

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
