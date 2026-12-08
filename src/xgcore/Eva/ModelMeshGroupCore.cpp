#include "Eva/ModelMeshGroupCore.h"
#include "Eva/ModelCore.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmVertexBuffer.h"
#include "Eva/EmVertexDeclaration.h"

#include <cstdint>
#include <cstring>
#include <new>

namespace XG {
namespace Eva {

struct EMD_MESH_GROUP {
    struct Tables {
        unsigned char primitive_type;
        unsigned char texture_count;
        unsigned short mesh_count;
        unsigned int texture_offset;
        unsigned int mesh_offset;
    };

    template <class Count>
    struct Layout {
        Count vertex_size;
        Count vertex_count;
        unsigned int vertex_offset;
        unsigned int name_offset;
        Tables tables;
    };

    EmVector vectors[3];
    unsigned int vertex_format;
    union {
        Layout<unsigned short> legacy;
        Layout<unsigned int> extended;
    };
};

unsigned long long sub_1800aba70(const EMD_MESH* mesh, const void* base);

static bool hasExtendedMeshGroupLayout(const EMD_HEADER* header) {
    return header->version_major > 1 || (header->version_major == 1 && header->version_minor == 1);
}

static const EMD_MESH* meshAt(const EMD_MESH_GROUP* group, const EMD_MESH_GROUP::Tables& tables,
                             unsigned int index) {
    if (index >= tables.mesh_count || !tables.mesh_offset)
        return nullptr;
    const auto* origin = reinterpret_cast<const char*>(group);
    const auto* offsets = reinterpret_cast<const unsigned int*>(origin + tables.mesh_offset);
    if (!offsets)
        return nullptr;
    const unsigned int offset = offsets[index];
    return offset ? reinterpret_cast<const EMD_MESH*>(origin + offset) : nullptr;
}

ModelMeshGroupCore::ModelMeshGroupCore(const EMD_MESH_GROUP* group, const void* base) {
    std::memset(vectors, 0, sizeof(vectors));
    vertex_format = vertex_size = vertex_count = primitive_type = texture_count = mesh_count = 0;
    vertex_declaration = -1;
    vertex_buffer = ~0u;
    name = nullptr;
    textures = nullptr;
    meshes = nullptr;
    empty = 1;
    if (!group || !base)
        return;

    auto* storage = reinterpret_cast<char*>(this + 1);
    for (int i = 0; i < 3; ++i)
        _mm_store_ps(&vectors[i].x, group->vectors[i].v);
    vertex_format = group->vertex_format;
    const bool extended = hasExtendedMeshGroupLayout(static_cast<const EMD_HEADER*>(base));
    const auto& tables = extended ? group->extended.tables : group->legacy.tables;
    vertex_size = extended ? group->extended.vertex_size : group->legacy.vertex_size;
    vertex_count = extended ? group->extended.vertex_count : group->legacy.vertex_count;
    primitive_type = tables.primitive_type;
    texture_count = tables.texture_count;
    mesh_count = tables.mesh_count;
    empty = vertex_count == 0 || mesh_count == 0;
    vertex_declaration = EmVsDeclContainer::GetInstance()->GetIndex(vertex_format);

    const auto* origin = reinterpret_cast<const char*>(group);
    if (vertex_count) {
        const unsigned int offset = extended ? group->extended.vertex_offset : group->legacy.vertex_offset;
        vertex_buffer = EmVertexBufferMemoryPool::m_pInstance->CreateAddVB(
            offset ? origin + offset : nullptr, vertex_count, vertex_size, EM_VERTEX_BUFFER_USAGE_DEFAULT, 0);
    }

    const unsigned int name_offset = extended ? group->extended.name_offset : group->legacy.name_offset;
    if (name_offset) {
        const char* source = origin + name_offset;
        if (source) {
            name = storage;
            storage += std::strlen(source) + 1;
            std::strcpy(name, source);
        }
    }

    if (texture_count) {
        textures = reinterpret_cast<ModelTextureInfo*>((reinterpret_cast<std::uintptr_t>(storage) + 3)
                                                       & ~std::uintptr_t(3));
        storage = reinterpret_cast<char*>(textures + texture_count);
        const auto* source = reinterpret_cast<const ModelTextureInfo*>(origin + tables.texture_offset);
        for (unsigned int i = 0; i < texture_count; ++i)
            textures[i] = source[i];
    }

    if (mesh_count) {
        meshes = reinterpret_cast<ModelMeshCore**>((reinterpret_cast<std::uintptr_t>(storage) + 7)
                                                   & ~std::uintptr_t(7));
        storage = reinterpret_cast<char*>(meshes + mesh_count);
        for (unsigned int i = 0; i < mesh_count; ++i) {
            const auto* mesh = meshAt(group, tables, i);
            if (mesh) {
                auto* aligned = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                                        & ~std::uintptr_t(15));
                meshes[i] = ::new (aligned) ModelMeshCore(mesh, base);
                storage = aligned + sub_1800aba70(mesh, base);
            } else {
                meshes[i] = nullptr;
            }
        }
    }
}

ModelMeshGroupCore::~ModelMeshGroupCore() {
    if (meshes) {
        for (unsigned int i = 0; i < mesh_count; ++i) {
            const auto* mesh = meshes[i];
            if (mesh) {
                const unsigned int handle = mesh->index_buffer;
                if (handle != ~0u)
                    EmIndexBufferMemoryPool::m_pInstance->Remove(handle);
            }
        }
    }
    if (vertex_buffer != ~0u)
        EmVertexBufferMemoryPool::m_pInstance->Remove(vertex_buffer);
}

unsigned int ModelMeshGroupCore::GetPrimitiveType() const { return primitive_type; }
unsigned int ModelMeshGroupCore::GetVertexNum() const { return vertex_count; }
unsigned int ModelMeshGroupCore::GetVertexSize() const { return vertex_size; }
int ModelMeshGroupCore::IsEmpty() const { return empty; }

const ModelTextureInfo* ModelMeshGroupCore::GetTexture(unsigned int index) const {
    return index < texture_count ? &textures[index] : nullptr;
}

const ModelMeshCore* ModelMeshGroupCore::GetMesh(unsigned int index) const {
    return index < mesh_count ? meshes[index] : nullptr;
}

unsigned long long sub_1800ab6e0(const EMD_MESH_GROUP* group, const void* base) {
    unsigned long long size = sizeof(ModelMeshGroupCore);
    if (!group || !base)
        return size;

    const bool extended = hasExtendedMeshGroupLayout(static_cast<const EMD_HEADER*>(base));
    const auto& tables = extended ? group->extended.tables : group->legacy.tables;
    const unsigned int name_offset = extended ? group->extended.name_offset : group->legacy.name_offset;
    if (name_offset) {
        const auto* name = reinterpret_cast<const char*>(group) + name_offset;
        if (name)
            size += std::strlen(name) + 1;
    }
    if (tables.texture_count)
        size = ((size + 3) & ~3ULL) + tables.texture_count * sizeof(ModelTextureInfo);
    const unsigned int count = tables.mesh_count;
    if (count) {
        size = ((size + 7) & ~7ULL) + count * sizeof(ModelMeshCore*);
        for (unsigned int i = 0; i < count; ++i) {
            const auto* mesh = meshAt(group, tables, i);
            if (mesh)
                size = ((size + 15) & ~15ULL) + sub_1800aba70(mesh, base);
        }
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
