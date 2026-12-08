#include "Eva/EmNodeNameMap.h"
#include "Eva/EmMotion.h"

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

unsigned long long EmNodeNameMap::CalcHeapSize(const EMO_NODE_HEAD* object) {
    return (sizeof(EmNodeNameMap) + sizeof(int) * object->node_count + 15) & ~15ULL;
}

void EmNodeNameMap::Create(const EMO_NODE_HEAD* object, const EMO_NODE_HEAD* motion) {
    const char* object_base = reinterpret_cast<const char*>(object);
    const char* motion_base = reinterpret_cast<const char*>(motion);
    const auto* object_names = reinterpret_cast<const unsigned int*>(object_base + object->node_name_table_offset);
    m_motion_crc32 = motion->crc32;
    m_motion_crc32_2 = motion->crc32_2;
    m_through = 1;
    for (int i = 0; i < object->node_count; ++i) {
        const char* name = object_base + object_names[i];
        const auto* motion_names = reinterpret_cast<const unsigned int*>(motion_base + motion->node_name_table_offset);
        int index = -1;
        for (int j = 0; j < motion->node_count; ++j) {
            if (_stricmp(motion_base + motion_names[j], name) == 0) {
                index = j;
                break;
            }
        }
        m_indices[i] = index;
        if (m_indices[i] != i)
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
