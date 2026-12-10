#include "Eva/ModelMeshCore.h"
#include "Eva/ModelCore.h"
#include "Eva/EmIndexBuffer.h"

#include <cstdint>
#include <cstring>

namespace XG {
namespace Eva {

unsigned int createAddIB(EmIndexBufferDesc& desc, EmHandlePool<EmIndexBuffer>& pool);

static bool hasExtendedMeshLayout(const EMD_HEADER* header) {
    return 1 < header->version_major || (1 == header->version_major && 1 == header->version_minor);
}

static const char* nodeNameAtLayout(const EMD_MESH* mesh, unsigned int index,
                                   unsigned int count, unsigned int table_offset) {
    if (index >= count || !table_offset)
        return nullptr;
    const auto* origin = reinterpret_cast<const char*>(mesh);
    const auto* table = reinterpret_cast<const unsigned int*>(origin + table_offset);
    if (!table)
        return nullptr;
    const unsigned int offset = table[index];
    return offset ? origin + offset : nullptr;
}

// The file layout is selected on each lookup, including after index upload.
static const char* nodeNameAt(const EMD_MESH* mesh, const EMD_HEADER* header,
                             unsigned int index) {
    if (hasExtendedMeshLayout(header))
        return nodeNameAtLayout(mesh, index, mesh->extended.node_count,
                                mesh->extended.node_name_table_offset);
    return nodeNameAtLayout(mesh, index, mesh->legacy.node_count,
                            mesh->legacy.node_name_table_offset);
}

ModelMeshCore::ModelMeshCore(const EMD_MESH* mesh, const void* base) {
    index_buffer = ~0u;
    index_count = 0;
    node_count = 0;
    node_names = nullptr;
    if (!mesh || !base)
        return;

    const auto* header = static_cast<const EMD_HEADER*>(base);
    index_count = hasExtendedMeshLayout(header) ? mesh->extended.index_count : mesh->legacy.index_count;
    node_count = hasExtendedMeshLayout(header) ? mesh->extended.node_count : mesh->legacy.node_count;
    if (index_count) {
        auto* pool = EmIndexBufferMemoryPool::m_pInstance;
        const unsigned int offset = hasExtendedMeshLayout(header) ? mesh->extended.index_offset : mesh->legacy.index_offset;
        const void* indices = offset ? reinterpret_cast<const char*>(mesh) + offset : nullptr;
        EmIndexBufferDesc desc;
        desc.data = indices;
        desc.count = index_count;
        index_buffer = createAddIB(desc, pool->m_pool);
    }
    if (!node_count)
        return;

    const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelMeshCore);
    node_names = reinterpret_cast<char**>((address + 7) & ~std::uintptr_t(7));
    auto* output = reinterpret_cast<char*>(node_names + node_count);
    for (unsigned int i = 0; i < node_count; ++i) {
        const char* name = nodeNameAt(mesh, header, i);
        // An absent name leaves the destination slot untouched.
        if (name) {
            node_names[i] = output;
            output += std::strlen(name) + 1;
            std::strcpy(node_names[i], name);
        }
    }
}

ModelMeshCore::~ModelMeshCore() noexcept(false) {
    if (index_buffer != ~0u)
        EmIndexBufferMemoryPool::m_pInstance->Remove(index_buffer);
}

unsigned int ModelMeshCore::GetVertexIndexBufferHandle() const { return index_buffer; }

const char* ModelMeshCore::GetNodeName(unsigned int index) const {
    return index < node_count ? node_names[index] : nullptr;
}

unsigned long long sub_1800aba70(const EMD_MESH* mesh, const void* base) {
    unsigned long long size = sizeof(ModelMeshCore);
    if (mesh && base) {
        const auto* header = static_cast<const EMD_HEADER*>(base);
        const unsigned int count = hasExtendedMeshLayout(header) ? mesh->extended.node_count : mesh->legacy.node_count;
        if (count) {
            size += count * sizeof(char*);
            for (unsigned int i = 0; i < count; ++i) {
                const char* name = nodeNameAt(mesh, header, i);
                if (name)
                    size += std::strlen(name) + 1;
            }
        }
    }
    return (size + 15) & ~15ULL;
}

}  // namespace Eva
}  // namespace XG
