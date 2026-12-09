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
    if (count) {
        size += count * sizeof(ModelMeshGroup*);
        for (unsigned int i = 0; i < count; ++i) {
            const auto* group = i < count ? core->m_mesh_groups[i] : nullptr;
            if (!group)
                continue;

            size = (size + 15) & ~15ULL;
            unsigned long long group_size = sizeof(ModelMeshGroup);
            const unsigned int mesh_count = group->mesh_count;
            if (mesh_count) {
                group_size += mesh_count * sizeof(ModelMesh*);
                for (unsigned int j = 0; j < mesh_count; ++j) {
                    const auto* mesh = j < mesh_count ? group->meshes[j] : nullptr;
                    if (mesh) {
                        group_size = (group_size + 15) & ~15ULL;
                        unsigned long long mesh_size = sizeof(ModelMesh);
                        if (mesh->node_count) {
                            mesh_size += mesh->node_count * sizeof(int);
                            mesh_size = (mesh_size + 15) & ~15ULL;
                        }
                        group_size += mesh_size;
                    }
                }
            }

            // The two sampler tables are separate aligned allocations.
            const unsigned long long table_bytes = group->texture_count * sizeof(unsigned int);
            unsigned long long sampler_size = sizeof(ModelSamplerArray) + table_bytes;
            sampler_size = (sampler_size + 3) & ~3ULL;
            sampler_size = (sampler_size + table_bytes + 15) & ~15ULL;
            group_size = (((group_size + 7) & ~7ULL) + sampler_size + 15) & ~15ULL;
            size += group_size;
        }
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
