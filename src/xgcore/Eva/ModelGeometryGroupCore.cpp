#include "Eva/ModelGeometryGroupCore.h"

#include <cstdint>
#include <new>

namespace XG {
namespace Eva {

unsigned long long sub_1800ab1b0(const EMD_GEOMETRY* geometry, const void* base);

static __forceinline const EMD_GEOMETRY* geometryAt(const EMD_GEOMETRY_GROUP* group,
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

ModelGeometryGroupCore::ModelGeometryGroupCore(const EMD_GEOMETRY_GROUP* group, const void* base)
    : geometry_count(0), geometries(nullptr) {
    if (!group || !base)
        return;
    geometry_count = group->geometry_count;
    if (!geometry_count)
        return;

    const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelGeometryGroupCore);
    geometries = reinterpret_cast<ModelGeometryCore**>((address + 7) & ~std::uintptr_t(7));
    auto* storage = reinterpret_cast<char*>(geometries + geometry_count);
    for (unsigned int i = 0; i < geometry_count; ++i) {
        const auto* geometry = geometryAt(group, i, group->geometry_count, group->geometry_table_offset);
        if (geometry) {
            auto* aligned = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                                    & ~std::uintptr_t(15));
            geometries[i] = ::new (aligned) ModelGeometryCore(geometry, base);
            storage = aligned + sub_1800ab1b0(geometry, base);
        } else {
            geometries[i] = nullptr;
        }
    }
}

ModelGeometryGroupCore::~ModelGeometryGroupCore() {
    if (!geometries)
        return;
    for (unsigned int i = 0; i < geometry_count; ++i) {
        auto* geometry = geometries[i];
        if (geometry)
            geometry->~ModelGeometryCore();
    }
}

const ModelGeometryCore* ModelGeometryGroupCore::GetGeometry(unsigned int index) const {
    return index < geometry_count ? geometries[index] : nullptr;
}

unsigned long long sub_1800aaec0(const EMD_GEOMETRY_GROUP* group, const void* base) {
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

}  // namespace Eva
}  // namespace XG
