#pragma once

#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

struct EMD_GEOMETRY_GROUP {
    unsigned short unk00;
    unsigned short geometry_count;
    unsigned int geometry_table_offset;
};

class ModelCore;
class ModelGeometryCore;

class XGCORE_API ModelGeometryGroupCore : public NonCopyable<ModelGeometryGroupCore> {
    ModelGeometryGroupCore& operator=(const ModelGeometryGroupCore&) = delete;  // not exported

public:
    // The target permits child cleanup to unwind without a termination handler.
    ~ModelGeometryGroupCore() noexcept(false);
    const ModelGeometryCore* GetGeometry(unsigned int index) const;

    unsigned int geometry_count;
    ModelGeometryCore** geometries;

private:
    friend class ModelCore;
    ModelGeometryGroupCore(const EMD_GEOMETRY_GROUP* group, const void* base);
};

static_assert(sizeof(ModelGeometryGroupCore) == 0x10, "Geometry group core size");

// Size of the group header, pointer table, and its aligned child geometry.
unsigned long long sub_1800aaec0(const EMD_GEOMETRY_GROUP* group, const void* base);

#ifdef XGCORE_EXPORTS
struct EMD_GEOMETRY;
unsigned long long sub_1800ab1b0(const EMD_GEOMETRY* geometry, const void* base);

namespace detail {

// Shared size/lookup definitions for the original in-module inlining boundary.
__forceinline const EMD_GEOMETRY* geometryAt(const EMD_GEOMETRY_GROUP* group,
                                                   unsigned int index, unsigned int count,
                                                   unsigned int table_offset) {
    if (index >= count || !table_offset)
        return nullptr;
    const auto* origin = reinterpret_cast<const char*>(group);
    const auto* table = reinterpret_cast<const unsigned int*>(origin + table_offset);
    if (!table)
        return nullptr;
    const unsigned int offset = table[index];
    return offset ? reinterpret_cast<const EMD_GEOMETRY*>(origin + offset) : nullptr;
}

// The original size caller contains this loop inline; /Ob2 alone retains a call.
__forceinline unsigned long long modelGeometryGroupSize(const EMD_GEOMETRY_GROUP* group, const void* base) {
    unsigned long long size = sizeof(ModelGeometryGroupCore);
    if (!group || !base)
        return size;
    const unsigned int count = group->geometry_count;
    if (!count)
        return size;
    size += count * sizeof(ModelGeometryCore*);
    const unsigned int table_offset = group->geometry_table_offset;
    for (unsigned int i = 0; i < count; ++i) {
        const auto* geometry = geometryAt(group, i, count, table_offset);
        if (geometry)
            size = ((size + 15) & ~15ULL) + sub_1800ab1b0(geometry, base);
    }
    return (size + 15) & ~15ULL;
}

}  // namespace detail
#endif

}  // namespace Eva
}  // namespace XG
