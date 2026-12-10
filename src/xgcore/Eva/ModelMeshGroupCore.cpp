#include "Eva/ModelMeshGroupCore.h"
#include "Eva/ModelMeshCore.h"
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

static bool hasExtendedMeshGroupLayout(const EMD_HEADER* header) {
    return 1 < header->version_major || (1 == header->version_major && 1 == header->version_minor);
}

static unsigned char primitiveType(const EMD_MESH_GROUP* group, const EMD_HEADER* header) {
    if (hasExtendedMeshGroupLayout(header))
        return group->extended.tables.primitive_type;
    return group->legacy.tables.primitive_type;
}

static unsigned char textureCount(const EMD_MESH_GROUP* group, const EMD_HEADER* header) {
    if (hasExtendedMeshGroupLayout(header))
        return group->extended.tables.texture_count;
    return group->legacy.tables.texture_count;
}

static unsigned short meshCount(const EMD_MESH_GROUP* group, const EMD_HEADER* header) {
    if (hasExtendedMeshGroupLayout(header))
        return group->extended.tables.mesh_count;
    return group->legacy.tables.mesh_count;
}

static const ModelTextureInfo* textureAtLayout(const EMD_MESH_GROUP* group, unsigned int index,
                                              unsigned int count, unsigned int table_offset) {
    if (index >= count || !table_offset)
        return nullptr;
    return reinterpret_cast<const ModelTextureInfo*>(
        reinterpret_cast<const char*>(group) + table_offset) + index;
}

static const ModelTextureInfo* textureAt(const EMD_MESH_GROUP* group, const EMD_HEADER* header,
                                        unsigned int index) {
    if (hasExtendedMeshGroupLayout(header))
        return textureAtLayout(group, index, group->extended.tables.texture_count,
                               group->extended.tables.texture_offset);
    return textureAtLayout(group, index, group->legacy.tables.texture_count,
                           group->legacy.tables.texture_offset);
}

static const EMD_MESH* meshAtLayout(const EMD_MESH_GROUP* group, unsigned int index,
                                   unsigned int count, unsigned int table_offset) {
    if (index >= count || !table_offset)
        return nullptr;
    const auto* origin = reinterpret_cast<const char*>(group);
    const auto* offsets = reinterpret_cast<const unsigned int*>(origin + table_offset);
    if (!offsets)
        return nullptr;
    const unsigned int offset = offsets[index];
    return offset ? reinterpret_cast<const EMD_MESH*>(origin + offset) : nullptr;
}

static const EMD_MESH* meshAt(const EMD_MESH_GROUP* group, const EMD_HEADER* header,
                             unsigned int index) {
    if (hasExtendedMeshGroupLayout(header))
        return meshAtLayout(group, index, group->extended.tables.mesh_count,
                            group->extended.tables.mesh_offset);
    return meshAtLayout(group, index, group->legacy.tables.mesh_count,
                        group->legacy.tables.mesh_offset);
}

ModelMeshGroupCore::ModelMeshGroupCore(const EMD_MESH_GROUP* group, const void* base) {
    std::memset(vectors, 0, sizeof(vectors));
    vertex_format = 0;
    vertex_size = 0;
    vertex_count = 0;
    primitive_type = 0;
    texture_count = 0;
    mesh_count = 0;
    vertex_declaration = -1;
    vertex_buffer = ~0u;
    name = nullptr;
    textures = nullptr;
    meshes = nullptr;
    empty = 1;
    if (!group || !base)
        return;

    auto* storage = reinterpret_cast<char*>(this + 1);
    _mm_store_ps(&vectors[0].x, group->vectors[0].v);
    _mm_store_ps(&vectors[1].x, group->vectors[1].v);
    _mm_store_ps(&vectors[2].x, group->vectors[2].v);
    vertex_format = group->vertex_format;
    const auto* header = static_cast<const EMD_HEADER*>(base);
    vertex_size = hasExtendedMeshGroupLayout(header) ? group->extended.vertex_size : group->legacy.vertex_size;
    vertex_count = hasExtendedMeshGroupLayout(header) ? group->extended.vertex_count : group->legacy.vertex_count;
    primitive_type = primitiveType(group, header);
    texture_count = textureCount(group, header);
    mesh_count = meshCount(group, header);
    empty = vertex_count == 0 || mesh_count == 0;
    EmVsDeclContainer* declarations = EmVsDeclContainer::GetInstance();
    vertex_declaration = declarations->GetIndex(vertex_format);

    const auto* origin = reinterpret_cast<const char*>(group);
    if (vertex_count) {
        const unsigned int offset = hasExtendedMeshGroupLayout(header) ? group->extended.vertex_offset : group->legacy.vertex_offset;
        vertex_buffer = EmVertexBufferMemoryPool::m_pInstance->CreateAddVB(
            offset ? origin + offset : nullptr, vertex_count, vertex_size, EM_VERTEX_BUFFER_USAGE_DEFAULT, 0);
    }

    const unsigned int name_offset = hasExtendedMeshGroupLayout(header) ? group->extended.name_offset : group->legacy.name_offset;
    if (name_offset) {
        const char* source = origin + name_offset;
        if (source) {
            char* output = storage;
            name = output;
            storage += std::strlen(source) + 1;
            std::strcpy(output, source);
        }
    }

    if (texture_count) {
        textures = reinterpret_cast<ModelTextureInfo*>((reinterpret_cast<std::uintptr_t>(storage) + 3)
                                                       & ~std::uintptr_t(3));
        storage = reinterpret_cast<char*>(textures + texture_count);
        for (unsigned int i = 0; i < texture_count; ++i)
            textures[i] = *textureAt(group, header, i);
    }

    if (mesh_count) {
        meshes = reinterpret_cast<ModelMeshCore**>((reinterpret_cast<std::uintptr_t>(storage) + 7)
                                                   & ~std::uintptr_t(7));
        storage = reinterpret_cast<char*>(meshes + mesh_count);
        for (unsigned int i = 0; i < mesh_count; ++i) {
            const auto* mesh = meshAt(group, header, i);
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

    const auto* header = static_cast<const EMD_HEADER*>(base);
    const unsigned int name_offset = hasExtendedMeshGroupLayout(header) ? group->extended.name_offset : group->legacy.name_offset;
    if (name_offset) {
        const auto* name = reinterpret_cast<const char*>(group) + name_offset;
        if (name)
            size += std::strlen(name) + 1;
    }
    const unsigned int textures = textureCount(group, header);
    if (textures)
        size = ((size + 3) & ~3ULL) + textures * sizeof(ModelTextureInfo);
    const unsigned int count = meshCount(group, header);
    if (count) {
        size = ((size + 7) & ~7ULL) + count * sizeof(ModelMeshCore*);
        for (unsigned int i = 0; i < count; ++i) {
            const auto* mesh = meshAt(group, header, i);
            if (mesh)
                size = ((size + 15) & ~15ULL) + sub_1800aba70(mesh, base);
        }
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
