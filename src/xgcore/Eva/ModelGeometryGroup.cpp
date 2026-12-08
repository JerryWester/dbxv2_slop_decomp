#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroupCore.h"

#include <cstdint>
#include <new>

namespace XG {
namespace Eva {

class ModelSamplerArray {
public:
    ~ModelSamplerArray();
};

class ModelMeshGroup {
public:
    char unk00[0x18];
    ModelSamplerArray* samplers;
};

ModelGeometryGroup::ModelGeometryGroup(ModelGeometryGroupCore* core, int index)
    : m_core(core), m_index(index), m_geometry_count(0), m_geometries(nullptr), unk18(0) {
    if (!core)
        return;
    const unsigned int count = core->geometry_count;
    m_geometry_count = count;
    if (!count)
        return;

    const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelGeometryGroup);
    m_geometries = reinterpret_cast<ModelGeometry**>((address + 7) & ~std::uintptr_t(7));
    auto* storage = reinterpret_cast<char*>(m_geometries + count);
    for (unsigned int i = 0; i < m_geometry_count; ++i) {
        auto* geometry = i < core->geometry_count ? core->geometries[i] : nullptr;
        if (geometry) {
            auto* aligned = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                                    & ~std::uintptr_t(15));
            m_geometries[i] = ::new (aligned) ModelGeometry(geometry);
            storage = aligned + sub_1800a9d90(geometry);
        } else {
            m_geometries[i] = nullptr;
        }
    }
}

ModelGeometryGroup::~ModelGeometryGroup() {
    if (!m_geometries)
        return;
    for (unsigned int i = 0; i < m_geometry_count; ++i) {
        const auto* geometry = m_geometries[i];
        if (geometry && geometry->mesh_groups) {
            for (unsigned int j = 0; j < geometry->mesh_group_count; ++j) {
                const auto* mesh_group = geometry->mesh_groups[j];
                if (mesh_group && mesh_group->samplers)
                    mesh_group->samplers->~ModelSamplerArray();
            }
        }
    }
}

unsigned long long sub_1800a9ba0(const ModelGeometryGroupCore* core) {
    unsigned long long size = sizeof(ModelGeometryGroup);
    if (!core)
        return size;

    const unsigned int count = core->geometry_count;
    size += count * sizeof(ModelGeometry*);
    for (unsigned int i = 0; i < count; ++i) {
        const auto* geometry = core->geometries[i];
        if (geometry)
            size = ((size + 15) & ~15ULL) + sub_1800a9d90(geometry);
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
