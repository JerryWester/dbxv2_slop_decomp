#include "Eva/EmNodeNameMap.h"
#include "Eva/EmMotion.h"
#include "XG/Heap.h"

#include <cstring>

namespace XG {
namespace Eva {

EmNodeNameMap::EmNodeNameMap(const EMO_NODE_HEAD* object) {
    m_node_count = object->node_count;
    m_indices = reinterpret_cast<int*>(this + 1);
    m_motion_crc32 = 0;
    m_motion_crc32_2 = 0;
    m_released = 1;
    m_through = 0;
}

inline EmNodeNameMap::~EmNodeNameMap() = default;

unsigned long long EmNodeNameMap::CalcHeapSize(const EMO_NODE_HEAD* object) {
    return (sizeof(EmNodeNameMap) + sizeof(int) * object->node_count + 15) & ~15ULL;
}

static inline const char* nodeName(const EMO_NODE_HEAD* head, int index,
                                   const unsigned int* names) {
    const char* base = reinterpret_cast<const char*>(head);
    if (!names)
        names = reinterpret_cast<const unsigned int*>(base + head->node_name_table_offset);
    return base + names[index];
}

static inline int findNodeIndex(const EMO_NODE_HEAD* head, const char* name) {
    const char* base = reinterpret_cast<const char*>(head);
    const auto* names = reinterpret_cast<const unsigned int*>(base + head->node_name_table_offset);
    for (int i = 0; i < head->node_count; ++i) {
        if (_stricmp(nodeName(head, i, names), name) == 0)
            return i;
    }
    return -1;
}

void EmNodeNameMap::Create(const EMO_NODE_HEAD* object, const EMO_NODE_HEAD* motion) {
    const char* object_base = reinterpret_cast<const char*>(object);
    const auto* object_names = reinterpret_cast<const unsigned int*>(object_base + object->node_name_table_offset);
    m_motion_crc32 = motion->crc32;
    m_motion_crc32_2 = motion->crc32_2;
    m_through = 1;
    for (int i = 0; i < object->node_count; ++i) {
        const char* name = nodeName(object, i, object_names);
        int index = findNodeIndex(motion, name);
        m_indices[i] = index;
        if (i != m_indices[i])
            m_through = 0;
    }
    m_released = 0;
}

void EmNodeNameMap::Release() {
    m_released = 1;
    m_through = 0;
}

int EmNodeNameMap::IsRelease() const { return m_released; }

int EmNodeNameMap::IsFit(const EMO_NODE_HEAD* motion) const {
    if (m_motion_crc32 != motion->crc32)
        return 0;
    return m_motion_crc32_2 == motion->crc32_2;
}

int EmNodeNameMap::Map(int index) const { return m_indices[index]; }

}  // namespace Eva
}  // namespace XG
