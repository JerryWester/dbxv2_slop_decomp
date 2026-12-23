#include "XG/Heap.h"
#include "Game/Menu/DArtMovieSearch.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Bodies are external.
const DArtMovieRecord* sub_1404c5510(DArtMovieSearchData* data, int id);
int sub_1404c5590(DArtMovieSearchData* data, int category, int index);
int shared_vfunc_1402A44E0(DArtMovieSearchData* data);
int Function73(int requirement, int mode);

// GUESS: save-data owner (dat_141568310); same pattern as DArtIllustSearch.
struct DArtMovieUnlockTable {
    unsigned char unknown00[1];
};
int sub_1408396b0(DArtMovieUnlockTable* table, int id);
struct DArtMovieSaveData {
    unsigned char unknown0000[0x1738];
    DArtMovieUnlockTable m_unlock1738;
};
int sub_140834740(DArtMovieSaveData* save, int flag);
struct DArtMovieSaveSystem {
    DArtMovieSaveData* GetSaveData();  // shared_vfunc_14004B9B0
};
extern DArtMovieSaveSystem* g_dart_movie_save_sys_8310;  // dat_141568310

DArtMovieSearch::DArtMovieSearch(DArtMovieSearchData* data) : DArtSearchSystem(data) {}

DArtMovieSearch::~DArtMovieSearch() {}

void DArtMovieSearch::vf15(int enable, int force) {
    if (!enable) {
        Data()->m_flags.reset();
        return;
    }
    for (std::pair<const int, std::vector<int> >& group : Data()->m_groups) {
        if (!force) {
            bool selected = false;
            for (int id : group.second) {
                if (Data()->m_flags.test(id)) {
                    selected = true;
                    break;
                }
            }
            if (selected) {
                continue;
            }
        }
        for (int id : group.second) {
            Data()->m_flags.set(id);
        }
    }
}

void DArtMovieSearch::vf14(int group) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it == Data()->m_groups.end()) {
        return;
    }
    std::vector<int>::iterator first = it->second.begin();
    std::vector<int>::iterator last = it->second.end();
    bool selected = false;
    for (std::vector<int>::iterator entry = first; entry != last; ++entry) {
        selected = Data()->m_flags.test(*entry);
        if (selected) {
            break;
        }
    }
    for (std::vector<int>::iterator entry = first; entry != last; ++entry) {
        Data()->m_flags.set(*entry, !selected);
    }
}

void DArtMovieSearch::vf13(int group, unsigned int index) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it != Data()->m_groups.end() && index < it->second.size()) {
        Data()->m_flags.flip(it->second[index]);
    }
}

void DArtMovieSearch::vf12(unsigned int id) {
    Data()->m_flags.flip(id);
}

int DArtMovieSearch::vf09(int group, unsigned int index) {
    std::map<int, std::vector<int> >& groups = Data()->m_groups;
    std::map<int, std::vector<int> >::iterator it = groups.find(group);
    if (it != groups.end() && index < it->second.size()) {
        return it->second[index];
    }
    return 0;
}

int DArtMovieSearch::vf08(int group) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it == Data()->m_groups.end()) {
        return 0;
    }
    return static_cast<int>(it->second.size());
}

int DArtMovieSearch::vf07() {
    return static_cast<int>(Data()->m_groups.size());
}

int DArtMovieSearch::vf04(int group) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it == Data()->m_groups.end()) {
        return -1;
    }
    for (DArtMovieRecord& movie : Data()->m_movies) {
        if (movie.group == group && IsUnlocked(movie.id)) {
            return -1;
        }
    }
    return 2;
}

const void* DArtMovieSearch::GetValue08(int id) {
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (record != nullptr) {
        return record->value08;
    }
    return nullptr;
}

int DArtMovieSearch::GetMovieCount() {
    return static_cast<int>(Data()->m_movies.size());
}

int DArtMovieSearch::GetMovieId(unsigned int index) {
    if (index >= Data()->m_movies.size()) {
        return -1;
    }
    return Data()->m_movies[index].id;
}

int DArtMovieSearch::GetValue10(int id) {
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (record != nullptr) {
        return record->value10;
    }
    return -1;
}

int DArtMovieSearch::GetPair28(int id, int* out) {
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (record != nullptr) {
        out[0] = record->pair28[0];
        out[1] = record->pair28[1];
        return 1;
    }
    return 0;
}

int DArtMovieSearch::vf06(int id) {
    return Data()->m_flags.test(id);
}

int DArtMovieSearch::vf05(int group, unsigned int index) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it != Data()->m_groups.end() && index < it->second.size()) {
        return Data()->m_flags.test(it->second[index]);
    }
    return 0;
}

int DArtMovieSearch::vf03(int group) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it != Data()->m_groups.end()) {
        for (int id : it->second) {
            (void)id;
            if (Data()->m_flags.test(it->first)) {
                return 1;
            }
        }
    }
    return 0;
}

int DArtMovieSearch::vf02() {
    return Data()->m_valuef0;
}

int DArtMovieSearch::IsSelected(int id) {
    if (vf02() == 0) {
        return 1;
    }
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (vf06(record->group)) {
        return 1;
    }
    return 0;
}

int DArtMovieSearch::IsRecordVisible(int category, int id) {
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (record == nullptr || record->id != id) {
        return 0;
    }
    if (category == 1) {
        DArtMovieSaveData* save = g_dart_movie_save_sys_8310->GetSaveData();
        if (save != nullptr && sub_1408396b0(&save->m_unlock1738, id) == 0) {
            return 0;
        }
        if (record->requirement > -1 && !Function73(record->requirement, 1)) {
            return 0;
        }
    }
    if (!IsUnlocked(id)) {
        return 0;
    }
    if (vf02() != 0) {
        record = sub_1404c5510(Data(), id);
        if (!vf06(record->group)) {
            return 0;
        }
    }
    return 1;
}

int DArtMovieSearch::IsUnlocked(int id) {
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (record->unlockCategory > -1 && record->unlockIndex > -1) {
        int unlocked;
        if (record->unlockCategory == 11 && record->unlockIndex == 10000) {
            unlocked = sub_1404c5590(Data(), 11, 4);
            unlocked |= sub_1404c5590(Data(), 11, 5);
        } else if (record->unlockCategory == 11 && record->unlockIndex == 10001) {
            unlocked = sub_1404c5590(Data(), 11, 6);
            unlocked |= sub_1404c5590(Data(), 11, 7);
        } else if (record->unlockCategory == 11 && record->unlockIndex == 10002) {
            unlocked = shared_vfunc_1402A44E0(Data());
        } else {
            unlocked = sub_1404c5590(Data(), record->unlockCategory, record->unlockIndex);
        }
        if (!unlocked) {
            return 0;
        }
    }
    if (record->saveFlag > -1) {
        DArtMovieSaveData* save = g_dart_movie_save_sys_8310->GetSaveData();
        if (!sub_140834740(save, record->saveFlag)) {
            return 0;
        }
    }
    if (record->requirement > -1 && !Function73(record->requirement, 1)) {
        return 0;
    }
    return 1;
}

int DArtMovieSearch::IsRecordAvailable(int category, int id) {
    const DArtMovieRecord* record = sub_1404c5510(Data(), id);
    if (record == nullptr || record->id != id) {
        return 0;
    }
    if (category == 1) {
        DArtMovieSaveData* save = g_dart_movie_save_sys_8310->GetSaveData();
        if (save != nullptr && sub_1408396b0(&save->m_unlock1738, id) == 0) {
            return 0;
        }
        if (record->requirement > -1 && !Function73(record->requirement, 1)) {
            return 0;
        }
    }
    return 1;
}

void DArtMovieSearch::vf11(int group, int enable) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it == Data()->m_groups.end()) {
        return;
    }
    for (int id : it->second) {
        Data()->m_flags.set(id, enable != 0);
    }
}

void DArtMovieSearch::vf10(int group, unsigned int index, int enable) {
    std::map<int, std::vector<int> >::iterator it = Data()->m_groups.find(group);
    if (it != Data()->m_groups.end() && index < it->second.size()) {
        Data()->m_flags.set(it->second[index], enable != 0);
    }
}

void DArtMovieSearch::vf01(int value) {
    Data()->m_valuef0 = value;
}

void DArtMovieSearch::SetCursor(int select, int start) {
    DArtMovieSearchData* data = Data();
    data->m_select_indexf4 = select;
    data->m_start_indexf8 = start;
}

int DArtMovieSearch::GetSelectIndex() {
    return Data()->m_select_indexf4;
}

int DArtMovieSearch::GetStartIndex() {
    return Data()->m_start_indexf8;
}
}}}  // namespace XG::Game::Menu
