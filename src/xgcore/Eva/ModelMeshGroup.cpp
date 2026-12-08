#include "Eva/ModelMeshGroup.h"
#include "Eva/EmMaterial.h"
#include "Eva/EmSampler.h"
#include "Eva/ModelMeshCore.h"
#include "Eva/ModelMeshGroupCore.h"

#include <cstdint>
#include <new>

namespace XG {
namespace Eva {

const unsigned int ModelSamplerArray::c_invalid_sampler_handle;

__forceinline ModelMesh::ModelMesh(ModelMeshCore* mesh) : core(mesh), node_count(0), node_indices(nullptr) {
    if (!mesh)
        return;
    node_count = mesh->node_count;
    if (node_count) {
        const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelMesh);
        node_indices = reinterpret_cast<int*>((address + 3) & ~std::uintptr_t(3));
        for (unsigned int i = 0; i < node_count; ++i)
            node_indices[i] = -1;
    }
}

__forceinline ModelSamplerArray::ModelSamplerArray(const ModelMeshGroupCore* core)
    : m_material(nullptr), m_revision(0) {
    if (!core)
        return;
    m_count = core->texture_count;
    if (!m_count)
        return;

    const auto address = reinterpret_cast<std::uintptr_t>(this) + sizeof(ModelSamplerArray);
    m_material_samplers = reinterpret_cast<unsigned int*>((address + 3) & ~std::uintptr_t(3));
    const auto end = reinterpret_cast<std::uintptr_t>(m_material_samplers + m_count);
    for (unsigned int i = 0; i < m_count; ++i)
        m_material_samplers[i] = c_invalid_sampler_handle;
    m_mesh_samplers = reinterpret_cast<unsigned int*>((end + 3) & ~std::uintptr_t(3));
    for (unsigned int i = 0; i < m_count; ++i)
        m_mesh_samplers[i] = c_invalid_sampler_handle;
}

ModelSamplerArray::~ModelSamplerArray() {
    for (unsigned int i = 0; i < m_count; ++i) {
        auto* pool = EmSamplerMemoryPool::m_pInstance;
        auto* material = m_material_samplers;
        if (material[i] != c_invalid_sampler_handle) {
            pool->Remove(material[i]);
            material[i] = c_invalid_sampler_handle;
        }
        auto* mesh = m_mesh_samplers;
        if (mesh[i] != c_invalid_sampler_handle) {
            pool->Remove(mesh[i]);
            mesh[i] = c_invalid_sampler_handle;
        }
    }
}

unsigned int ModelSamplerArray::GetMaterialSampler(unsigned int index) const {
    if (index >= m_count)
        return c_invalid_sampler_handle;
    return m_material_samplers[index];
}

unsigned int ModelSamplerArray::GetMeshSampler(unsigned int index) const {
    if (index >= m_count)
        return c_invalid_sampler_handle;
    return m_mesh_samplers[index];
}

ModelMeshGroup::ModelMeshGroup(ModelMeshGroupCore* data)
    : core(data), unk08(-1), mesh_count(0), meshes(nullptr), samplers(nullptr) {
    if (!data)
        return;

    auto* storage = reinterpret_cast<char*>(this + 1);
    mesh_count = data->mesh_count;
    if (mesh_count) {
        meshes = reinterpret_cast<ModelMesh**>((reinterpret_cast<std::uintptr_t>(storage) + 7)
                                               & ~std::uintptr_t(7));
        storage = reinterpret_cast<char*>(meshes + mesh_count);
        for (unsigned int i = 0; i < mesh_count; ++i) {
            auto* mesh = i < data->mesh_count ? data->meshes[i] : nullptr;
            if (mesh) {
                storage = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 15)
                                                   & ~std::uintptr_t(15));
                meshes[i] = ::new (storage) ModelMesh(mesh);
                storage += (sizeof(ModelMesh) + mesh->node_count * sizeof(int) + 15) & ~15ULL;
            } else {
                meshes[i] = nullptr;
            }
        }
    }
    auto* aligned = reinterpret_cast<char*>((reinterpret_cast<std::uintptr_t>(storage) + 7)
                                            & ~std::uintptr_t(7));
    samplers = ::new (aligned) ModelSamplerArray(data);
    RefreshSamplers(nullptr);
}

ModelMeshGroup::~ModelMeshGroup() noexcept(false) {
    if (samplers)
        samplers->~ModelSamplerArray();
}

const ModelMesh* ModelMeshGroup::GetMesh(unsigned int index) const {
    return index < mesh_count ? meshes[index] : nullptr;
}

unsigned long long sub_1800aa0b0(const ModelMeshGroupCore* core) {
    unsigned long long size = sizeof(ModelMeshGroup);
    if (!core)
        return size;

    const unsigned int count = core->mesh_count;
    size += count * sizeof(ModelMesh*);
    for (unsigned int i = 0; i < count; ++i) {
        const auto* mesh = core->meshes[i];
        if (mesh) {
            const auto mesh_size = (sizeof(ModelMesh) + mesh->node_count * sizeof(int) + 15) & ~15ULL;
            size = ((size + 15) & ~15ULL) + mesh_size;
        }
    }
    const auto sampler_size = (sizeof(ModelSamplerArray) + 2 * sizeof(unsigned int) * core->texture_count + 15)
                              & ~15ULL;
    return (((size + 7) & ~7ULL) + sampler_size + 15) & ~15ULL;
}

__declspec(noinline) __declspec(safebuffers) void ModelMeshGroup::RefreshSamplers(const EmMaterial* material) {
    static const unsigned int addresses[] = {1, 2, 3};
    static const unsigned int filters[] = {1, 1, 2};

    const auto* param = material ? &material->m_context_param : nullptr;
    const auto* textures = core->textures;
    const unsigned int count = core->texture_count;
    for (unsigned int i = 0; i < count; ++i) {
        const auto* bytes = reinterpret_cast<const unsigned char*>(&textures[i]);
        GE::SamplerCreationDesc desc;
        desc.filter_min = 1;
        desc.filter_mag = 1;
        const unsigned int address_u = bytes[2] & 3;
        const unsigned int address_v = (bytes[2] >> 4) & 3;
        desc.address_u = addresses[address_u > 2 ? 2 : address_u];
        desc.address_v = addresses[address_v > 2 ? 2 : address_v];
        if (!param || !(param->m_texture_filter_mask & (1u << (i & 31)))) {
            const unsigned int filter_min = bytes[3] & 3;
            const unsigned int filter_mag = (bytes[3] >> 4) & 3;
            desc.filter_min = filters[filter_min > 2 ? 2 : filter_min];
            desc.filter_mag = filters[filter_mag > 2 ? 2 : filter_mag];
            desc.filter_mip = 2;
        }
        if (material)
            material->ReflectMaterialOnSamplerDesc(&desc, i);

        if (samplers && i < samplers->m_count) {
            auto* pool = EmSamplerMemoryPool::m_pInstance;
            auto* handles = material ? samplers->m_material_samplers : samplers->m_mesh_samplers;
            if (handles[i] != ModelSamplerArray::c_invalid_sampler_handle) {
                pool->Remove(handles[i]);
                handles[i] = ModelSamplerArray::c_invalid_sampler_handle;
            }
            handles[i] = pool->CreateAddSampler(desc);
        }
    }
    if (samplers) {
        samplers->m_material = material;
        samplers->m_revision = param ? param->m_revision : 0;
    }
}

}  // namespace Eva
}  // namespace XG
