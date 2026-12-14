#include "XG/Heap.h"
#include "Game/Menu/DArtIllustSearch.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Bodies are external.
const DArtSearchRecord* sub_1404c54b0(DArtSearchData* data, int id);

// GUESS: save-data owner (dat_141568310) and its unlock table at +0x1738.
struct DArtUnlockTable {
    unsigned char unknown00[1];
};
int sub_140839650(DArtUnlockTable* table, int id);
struct DArtSaveData {
    unsigned char unknown0000[0x1738];
    DArtUnlockTable m_unlock1738;
};
struct DArtSaveSystem {
    DArtSaveData* GetSaveData();  // shared_vfunc_14004B9B0
};
extern DArtSaveSystem* g_dart_save_sys_8310;  // dat_141568310

DArtIllustSearch::DArtIllustSearch() {}

DArtIllustSearch::~DArtIllustSearch() {}

void DArtIllustSearch::vf15(int enable, int force) {
    if (!enable) {
        m_data->m_flags.reset();
        return;
    }
    for (std::pair<const int, std::vector<int> >& group : m_data->m_groups) {
        if (!force) {
            bool selected = false;
            for (int id : group.second) {
                if (m_data->m_flags.test(id)) {
                    selected = true;
                    break;
                }
            }
            if (selected) {
                continue;
            }
        }
        for (int id : group.second) {
            m_data->m_flags.set(id);
        }
    }
}

void DArtIllustSearch::vf14(int group) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it == m_data->m_groups.end()) {
        return;
    }
    bool selected = false;
    for (int id : it->second) {
        selected = m_data->m_flags.test(id);
        if (selected) {
            break;
        }
    }
    for (int id : it->second) {
        m_data->m_flags.set(id, !selected);
    }
}

void DArtIllustSearch::vf13(int group, unsigned int index) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it != m_data->m_groups.end() && index < it->second.size()) {
        m_data->m_flags.flip(it->second[index]);
    }
}

void DArtIllustSearch::vf12(unsigned int id) {
    m_data->m_flags.flip(id);
}

int DArtIllustSearch::vf09(int group, unsigned int index) {
    std::map<int, std::vector<int> >& groups = m_data->m_groups;
    std::map<int, std::vector<int> >::iterator it = groups.find(group);
    if (it != groups.end() && index < it->second.size()) {
        return it->second[index];
    }
    return 0;
}

int DArtIllustSearch::vf08(int group) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it == m_data->m_groups.end()) {
        return 0;
    }
    return static_cast<int>(it->second.size());
}

int DArtIllustSearch::vf07() {
    return static_cast<int>(m_data->m_groups.size());
}

int DArtIllustSearch::vf04(int group) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it == m_data->m_groups.end()) {
        return 0;
    }
    if (it->second.size() <= 1) {
        return -1;
    }
    std::vector<int>::iterator id = it->second.begin();
    std::vector<int>::iterator end = it->second.end();
    bool first = m_data->m_flags.test(*id);
    for (++id; id != end; ++id) {
        if (m_data->m_flags.test(*id) != first) {
            return 1;
        }
    }
    return 0;
}

int DArtIllustSearch::vf06(int id) {
    return m_data->m_flags.test(id);
}

int DArtIllustSearch::vf05(int group, unsigned int index) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it != m_data->m_groups.end() && index < it->second.size()) {
        return m_data->m_flags.test(it->second[index]);
    }
    return 0;
}

int DArtIllustSearch::vf03(int group) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it != m_data->m_groups.end()) {
        for (int id : it->second) {
            if (m_data->m_flags.test(id)) {
                return 1;
            }
        }
    }
    return 0;
}

int DArtIllustSearch::vf02() {
    return m_data->m_value80;
}

int DArtIllustSearch::IsRecordVisible(int category, int id, int any) {
    const DArtSearchRecord* record = sub_1404c54b0(m_data, id);
    if (record == nullptr || record->id != id) {
        return 0;
    }
    if (category == 5) {
        DArtSaveData* save = g_dart_save_sys_8310->GetSaveData();
        if (save != nullptr && sub_140839650(&save->m_unlock1738, id) == 0) {
            return 0;
        }
    } else if (category != 0) {
        unsigned int type = category - 1;
        if (type >= 4 || record->category != static_cast<int>(type)) {
            return 0;
        }
    }
    if (vf02() == 0) {
        return 1;
    }
    std::bitset<256> mask;
    for (int i = 7; i >= 0; --i) {
        if (record->flags14[i] != 0) {
            mask |= std::bitset<256>(record->flags14[i]);
        }
        if (i == 0) {
            break;
        }
        mask <<= 32;
    }
    if ((m_data->m_flags & mask) == std::bitset<256>()) {
        return 0;
    }
    if (any) {
        return 1;
    }
    return (m_data->m_flags & mask) == mask;
}

void DArtIllustSearch::vf11(int group, int enable) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it == m_data->m_groups.end()) {
        return;
    }
    for (int id : it->second) {
        m_data->m_flags.set(id, enable != 0);
    }
}

void DArtIllustSearch::vf10(int group, unsigned int index, int enable) {
    std::map<int, std::vector<int> >::iterator it = m_data->m_groups.find(group);
    if (it != m_data->m_groups.end() && index < it->second.size()) {
        m_data->m_flags.set(it->second[index], enable != 0);
    }
}

void DArtIllustSearch::vf01(int value) {
    m_data->m_value80 = value;
}

void DArtIllustSearch::SetValues84(int first, int second) {
    DArtSearchData* data = m_data;
    data->m_value84 = first;
    data->m_value88 = second;
}
}}}  // namespace XG::Game::Menu
