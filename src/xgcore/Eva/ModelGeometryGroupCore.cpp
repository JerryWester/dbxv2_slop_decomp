#include "Eva/ModelGeometryGroupCore.h"
#include "Eva/ModelGeometryCore.h"

#include <cstdint>
#include <new>

namespace XG {
namespace Eva {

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
        const auto* geometry = detail::geometryAt(group, i, group->geometry_count, group->geometry_table_offset);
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

ModelGeometryGroupCore::~ModelGeometryGroupCore() noexcept(false) {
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
    return detail::modelGeometryGroupSize(group, base);
}

}  // namespace Eva
}  // namespace XG
