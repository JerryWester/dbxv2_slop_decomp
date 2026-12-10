#include "Eva/EmSpriteHeader.h"
#include <cstring>

namespace XG {
namespace Eva {
// GUESS: helper name. The original accepts the borrowed header and a name;
// each table entry addresses a record relative to the end of the header.
int FindSpriteNodeIndex(const EMS_HEADER* header, const char* name) {
    const char* data = reinterpret_cast<const char*>(header);
    const unsigned int* offsets = reinterpret_cast<const unsigned int*>(
        data + header->name_offsets);
    for (int index = 0; index < header->node_count; ++index, ++offsets) {
        if (strncmp(name, data + (static_cast<size_t>(*offsets) + sizeof(EMS_HEADER)), 0x20) == 0) return index;
    }
    return -1;
}
}  // namespace Eva
}  // namespace XG
