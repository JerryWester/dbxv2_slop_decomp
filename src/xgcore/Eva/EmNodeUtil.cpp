#include "Eva/EmMotion.h"

#include <cstring>

namespace XG {
namespace Eva {

template <short EMO_NODE_HEAD::*Count, unsigned int EMO_NODE_HEAD::*TableOffset>
static __forceinline int searchByName(const EMO_NODE_HEAD* head, const char* name) {
    const auto* base = reinterpret_cast<const char*>(head);
    const auto* offsets = reinterpret_cast<const unsigned int*>(base + (head->*TableOffset));
    for (int i = 0; i < (head->*Count); ++i) {
        const auto* table = offsets;
        if (!table)
            table = reinterpret_cast<const unsigned int*>(base + (head->*TableOffset));
        if (_stricmp(base + table[i], name) == 0)
            return i;
    }
    return -1;
}

int EmNodeUtil::SearchByName(const EMO_NODE_HEAD* head, const char* name) {
    return searchByName<&EMO_NODE_HEAD::node_count, &EMO_NODE_HEAD::node_name_table_offset>(head, name);
}

int EmNodeGroupUtil::SearchByName(const EMO_NODE_HEAD* head, const char* name) {
    return searchByName<&EMO_NODE_HEAD::node_group_count, &EMO_NODE_HEAD::node_group_name_table_offset>(head, name);
}

}  // namespace Eva
}  // namespace XG
