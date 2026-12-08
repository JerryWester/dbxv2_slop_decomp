#include "Eva/ModelGeometryCore.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmVertexBuffer.h"

#include <cstdint>
#include <cstring>
#include <new>

namespace XG {
namespace Eva {

struct ModelMeshCore {
    char unk00[8];
    unsigned int index_buffer;
};

class ModelMeshGroupCore {
public:
    char unk00[0x44];
    unsigned int mesh_count;
    char unk48[4];
    unsigned int vertex_buffer;
    char unk50[0x10];
    ModelMeshCore** meshes;

private:
    friend class ModelGeometryCore;
    ModelMeshGroupCore(const EMD_MESH_GROUP* group, const void* base);
};

unsigned long long sub_1800ab6e0(const EMD_MESH_GROUP* group, const void* base);

static __forceinline const EMD_MESH_GROUP* meshGroupAt(const EMD_GEOMETRY* geometry,
                                                      unsigned int index, unsigned int count,
                                                      unsigned int table_offset) {
    if (index >= count || !table_offset)
        return nullptr;
    const auto* origin = reinterpret_cast<const char*>(geometry);
    const auto* table = reinterpret_cast<const unsigned int*>(origin + table_offset);
    if (!table)
        return nullptr;
    const unsigned int offset = table[index];
    return offset ? reinterpret_cast<const EMD_MESH_GROUP*>(origin + offset) : nullptr;
}

ModelGeometryCore::ModelGeometryCore(const EMD_GEOMETRY* geometry, const void* base) {
    std::memset(m_vectors, 0, sizeof(m_vectors));
    m_mesh_group_count = 0;
    m_name = nullptr;
    m_mesh_groups = nullptr;
    if (!geometry || !base)
        return;

    for (int i = 0; i < 3; ++i)
        _mm_store_ps(&m_vectors[i].x, geometry->vectors[i].v);
    m_mesh_group_count = geometry->mesh_group_count;
    auto* storage = reinterpret_cast<char*>(this + 1);
    if (geometry->name_offset) {
        const auto* name = reinterpret_cast<const char*>(geometry) + geometry->name_offset;
        if (name) {
            m_name = storage;
            storage += std::strlen(name) + 1;
            std::strcpy(m_name, name);
        }
    }
    if (!m_mesh_group_count)
        return;

    m_mesh_groups = reinterpret_cast<ModelMeshGroupCore**>((reinterpret_cast<std::uintptr_t>(storage) + 7)
                                                           & ~std::uintptr_t(7));
    storage = reinterpret_cast<char*>(m_mesh_groups + m_mesh_group_count);
    for (unsigned int i = 0; i < m_mesh_group_count; ++i) {
        const auto* group = meshGroupAt(geometry, i, geometry->mesh_group_count, geometry->mesh_group_table_offset);
        if (group) {
            auto* aligned = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                                    & ~std::uintptr_t(15));
            m_mesh_groups[i] = ::new (aligned) ModelMeshGroupCore(group, base);
            storage = aligned + sub_1800ab6e0(group, base);
        } else {
            m_mesh_groups[i] = nullptr;
        }
    }
}

ModelGeometryCore::~ModelGeometryCore() {
    if (!m_mesh_groups)
        return;
    for (unsigned int i = 0; i < m_mesh_group_count; ++i) {
        const auto* group = m_mesh_groups[i];
        if (!group)
            continue;
        if (group->meshes) {
            for (unsigned int j = 0; j < group->mesh_count; ++j) {
                const auto* mesh = group->meshes[j];
                if (mesh) {
                    const unsigned int handle = mesh->index_buffer;
                    if (handle != ~0u)
                        EmIndexBufferMemoryPool::m_pInstance->Remove(handle);
                }
            }
        }
        if (group->vertex_buffer != ~0u)
            EmVertexBufferMemoryPool::m_pInstance->Remove(group->vertex_buffer);
    }
}

const ModelMeshGroupCore* ModelGeometryCore::GetMeshGroup(unsigned int index) const {
    return index < m_mesh_group_count ? m_mesh_groups[index] : nullptr;
}

unsigned long long sub_1800ab1b0(const EMD_GEOMETRY* geometry, const void* base) {
    unsigned long long size = sizeof(ModelGeometryCore);
    if (!geometry || !base)
        return size;

    if (geometry->name_offset) {
        const auto* name = reinterpret_cast<const char*>(geometry) + geometry->name_offset;
        if (name)
            size += std::strlen(name) + 1;
    }
    const unsigned int count = geometry->mesh_group_count;
    if (count) {
        size = ((size + 7) & ~7ULL) + count * sizeof(ModelMeshGroupCore*);
        const unsigned int table_offset = geometry->mesh_group_table_offset;
        for (unsigned int i = 0; i < count; ++i) {
            const auto* group = meshGroupAt(geometry, i, count, table_offset);
            if (group)
                size = ((size + 15) & ~15ULL) + sub_1800ab6e0(group, base);
        }
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
