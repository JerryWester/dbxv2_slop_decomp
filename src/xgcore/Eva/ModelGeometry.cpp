#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryCore.h"
#include "Eva/ModelMeshCore.h"
#include "Eva/ModelMeshGroup.h"
#include "Eva/ModelMeshGroupCore.h"

#include <cstdint>
#include <new>

namespace XG {
namespace Eva {

ModelGeometry::ModelGeometry(ModelGeometryCore* data)
    : core(data), mesh_group_count(0), unk0c(-1), mesh_groups(nullptr) {
    if (!data)
        return;
    mesh_group_count = data->m_mesh_group_count;
    if (!mesh_group_count)
        return;

    const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelGeometry);
    mesh_groups = reinterpret_cast<ModelMeshGroup**>((address + 7) & ~std::uintptr_t(7));
    auto* storage = reinterpret_cast<char*>(mesh_groups + mesh_group_count);
    for (unsigned int i = 0; i < mesh_group_count; ++i) {
        auto* group = i < data->m_mesh_group_count ? data->m_mesh_groups[i] : nullptr;
        if (group) {
            auto* aligned = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                                    & ~std::uintptr_t(15));
            mesh_groups[i] = ::new (aligned) ModelMeshGroup(group);
            storage = aligned + sub_1800aa0b0(group);
        } else {
            mesh_groups[i] = nullptr;
        }
    }
}

ModelGeometry::~ModelGeometry() {
    if (!mesh_groups)
        return;
    for (unsigned int i = 0; i < mesh_group_count; ++i) {
        const auto* group = mesh_groups[i];
        if (group && group->samplers)
            group->samplers->~ModelSamplerArray();
    }
}

const ModelMeshGroup* ModelGeometry::GetMeshGroup(unsigned int index) const {
    return index < mesh_group_count ? mesh_groups[index] : nullptr;
}

unsigned long long sub_1800a9d90(const ModelGeometryCore* core) {
    unsigned long long size = sizeof(ModelGeometry);
    if (!core)
        return (size + 15) & ~15ULL;

    const unsigned int count = core->m_mesh_group_count;
    size += count * sizeof(ModelMeshGroup*);
    for (unsigned int i = 0; i < count; ++i) {
        const auto* group = core->m_mesh_groups[i];
        if (!group)
            continue;

        unsigned long long group_size = sizeof(ModelMeshGroup) + group->mesh_count * sizeof(void*);
        for (unsigned int j = 0; j < group->mesh_count; ++j) {
            const auto* mesh = group->meshes[j];
            if (mesh) {
                // The runtime mesh has a 0x18-byte header, followed by its node indices.
                const auto mesh_size = (0x18 + mesh->node_count * sizeof(unsigned int) + 15) & ~15ULL;
                group_size = ((group_size + 15) & ~15ULL) + mesh_size;
            }
        }

        // The sampler array has a 0x28-byte header and two 4-byte entries per texture.
        const auto sampler_size = (0x28 + group->texture_count * 2 * sizeof(unsigned int) + 15) & ~15ULL;
        group_size = (((group_size + 7) & ~7ULL) + sampler_size + 15) & ~15ULL;
        size = ((size + 15) & ~15ULL) + group_size;
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
