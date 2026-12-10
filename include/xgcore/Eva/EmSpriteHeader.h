#pragma once

namespace XG {
namespace Eva {
// Required 32-byte EMS header prefix from #396. Field/helper names are inferred;
// reserved words and the rest of the sprite format remain uninterpreted.
struct EMS_HEADER {
    unsigned int reserved00[3];
    int node_count;                  // +0x0c: signed bound for name lookup
    unsigned int root_count;        // +0x10
    unsigned int name_offsets;      // +0x14: header-relative offset table
    unsigned int reserved18[2];
};
static_assert(sizeof(EMS_HEADER) == 0x20, "sprite header prefix");

// Compares fixed-width name records; does not validate offsets or own the data.
int FindSpriteNodeIndex(const EMS_HEADER* header, const char* name);
}  // namespace Eva
}  // namespace XG
