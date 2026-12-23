#include "Game/DABookData.h"
#include "XG/Heap.h"
#include <algorithm>

namespace std {
extern template vector<int>::vector(const vector<int>&);  // 0x1400ed410
extern template void vector<int>::_Tidy();                 // 0x1400577f0
}

namespace XG { namespace Game {

namespace {
struct GroupRow {
    int unknown00;
    int group;
    int id;
};
}  // namespace

int DABookIllustGroupData::GetGroups(std::vector<DABookGroup>* groups) const {
    if (GetTableCount() == 0) return 0;
    const int count = GetTableEntryCount(0);
    std::vector<const GroupRow*> rows;
    rows.clear();
    rows.resize(count);
    for (int i = 0; i < count; ++i) {
        const GroupRow* row = static_cast<const GroupRow*>(GetData2D(sizeof(GroupRow), i, 0));
        rows[i] = row;
    }
    std::sort(rows.begin(), rows.end(), [](const GroupRow* a, const GroupRow* b) {
        return a->group < b->group || (a->group == b->group && a->id < b->id);
    });
    groups->clear();
    int last = -1;
    const GroupRow** row = rows.data();
    for (int i = 0; i < count; ++i, ++row) {
        if (last != (*row)->group) {
            last = (*row)->group;
            DABookGroup group;
            group.group = last;
            groups->push_back(group);
        }
        groups->back().ids.push_back((*row)->id);
    }
    return 1;
}

}}  // namespace XG::Game
