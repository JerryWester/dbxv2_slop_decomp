#pragma once
#include <vector>

namespace XG {
namespace Game {
namespace Quest {

struct EventTableEntry {
    ~EventTableEntry();  // sub_1407f7050 (0xa8B)
    void Finalize();     // sub_1407f70d0
    unsigned __int64 m_data[0x15];  // 0xa8 bytes
};

// Stateless member at +0x30: its out-of-line default constructor and Clear()
// are both the shared empty function 0x14001f580, and the copy constructor
// copies nothing between +0x30 and +0x38.
struct EventTableSub30 {
    EventTableSub30();  // 0x14001f580 (empty, identical-code-folded)
    void Clear();       // 0x14001f580 (empty, identical-code-folded)
};

class EventTable {
public:
    explicit EventTable(int id);
    EventTable(const EventTable& other);
    virtual ~EventTable();

    int m_unk08;                             // +0x08
    int m_unk0c;                             // +0x0c
    int m_unk10;                             // +0x10
    // +0x14: padding (never initialized or copied)
    std::vector<EventTableEntry> m_entries;  // +0x18..+0x2f
    EventTableSub30 m_unk30;                 // +0x30..+0x37
    std::vector<int> m_vec38;                // +0x38..+0x4f
    int m_unk50;                             // +0x50
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
