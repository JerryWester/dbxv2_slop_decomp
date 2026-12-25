#include "Game/Event/TtlBattleCommon.h"

extern template void std::vector<XG::Game::Event::TtlSkillRecord>::_Tidy();  // 0x140907580

namespace XG {
namespace Game {
namespace Event {

// What the table returns when there is no such entry.
extern const TtlSkillRange g_no_skill_range;    // 0x1414c4a68
extern const TtlSkillRecord g_no_skill_record;  // 0x1414c4a90

void TtlSkillTable::Clear() { m_ranges.clear(); }

TtlSkillTable* TtlSkillTable::Get() { return GetForLoad(); }

TtlSkillTable* TtlSkillTable::GetForLoad() {
    static TtlSkillTable s_table;  // 0x1415901f8
    return &s_table;
}

const TtlSkillRange* TtlSkillTable::FindRange(int unk00, int unk04) {
    for (const TtlSkillRange& range : m_ranges) {
        if (range.m_unk00 == unk00 && range.m_unk04 == unk04) return &range;
    }
    return &g_no_skill_range;
}

const TtlSkillRange* TtlSkillTable::Func907370(int id) {
    if (id < m_ranges.size()) return &m_ranges[id];
    return &g_no_skill_range;
}

const TtlSkillRecord* TtlSkillTable::Find(const TtlSkillKey& id) {
    if (id.m_id >= 0 && id.m_id < m_ranges.size()) {
        const std::vector<TtlSkillRecord>& records = m_ranges[id.m_id].m_records;
        unsigned int index = id.m_unk04;
        if (index < records.size()) return &records[index];
    }
    return &g_no_skill_record;
}

const TtlSkillRecord* TtlSkillTable::GetRecord(int id, unsigned int index) {
    if (id >= 0 && id < m_ranges.size()) {
        const std::vector<TtlSkillRecord>& records = m_ranges[id].m_records;
        if (index < records.size()) return &records[index];
    }
    return &g_no_skill_record;
}

int Func9074B0(int unk0, int unk1) {
    int result;
    switch (unk1) {
        case 0: case 3: case 4: case 5: case 6: case 7: case 8:
        case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 23:
            result = 0;
            break;
        case 1: case 2: case 9: case 10: case 11: case 12: case 20: case 21: case 24:
            result = 1;
            break;
        default:
            result = -1;
            break;
    }
    if (unk0 == 1 && (result == 0 || result == 1)) result = 0;
    return result;
}

int TtlSkillRange::IsUsed() { return (m_places & PLACE_ALL) != 0; }

int TtlSkillRange::Contains(int offset) { return (m_places & offset) != 0; }

}  // namespace Event
}  // namespace Game
}  // namespace XG
