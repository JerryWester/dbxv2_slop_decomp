#include "Eva/Model.h"
#include "Eva/ModelCore.h"
#include "Eva/ModelGeometryGroupCore.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmTextureContainer.h"
#include "XG/Heap.h"

#include <cstdint>
#include <intrin.h>
#include <new>

struct ModelStorageSize {
    std::size_t bytes;
};

inline void* operator new(std::size_t, ModelStorageSize size) noexcept {
    return xgHeapAlloc(size.bytes, 16);
}

inline void operator delete(void* p, ModelStorageSize) noexcept {
    xgHeapFree(p);
}

namespace XG {
namespace Eva {

class ModelGeometryGroup {
public:
    ~ModelGeometryGroup();

    char unk00[0x18];
    unsigned int unk18;
    unsigned int unk1c;

private:
    friend class Model;
    ModelGeometryGroup(ModelGeometryGroupCore* core, int index);
};

class MaterialManager {
public:
    EmMaterialContainer* container;
    int owns_container;
    char unk0c[0xc];
    void* material_data;
};

extern ModelCoreStore* dat_1805f7f08;
ModelCore* sub_1800aa660(ModelCoreStore*, const EMD_HEADER*, unsigned int flags);
void sub_1800aa780(ModelCoreStore*, ModelCore*);
unsigned long long sub_1800a9ba0(const ModelGeometryGroupCore*);
unsigned long long sub_1800a9d90(const ModelGeometryCore*);
MaterialManager* sub_1800a90f0(EmMaterialContainer*, int owned);
void sub_1800a0510(void*);
int sub_1800aa520(ModelGeometryGroup*, EmMaterialContainer**);

__declspec(noinline) unsigned long long CalcModelSize(const ModelCore* core) {
    unsigned long long size = sizeof(Model);
    if (!core)
        return size;

    const unsigned int count = core->group_count;
    size += count * sizeof(ModelGeometryGroup*);
    for (unsigned int i = 0; i < count; ++i) {
        const auto* group = core->groups[i];
        if (!group)
            continue;

        const unsigned int geometry_count = group->geometry_count;
        unsigned long long group_size = sizeof(ModelGeometryGroup) + geometry_count * sizeof(void*);
        for (unsigned int j = 0; j < geometry_count; ++j) {
            const auto* geometry = group->geometries[j];
            if (geometry)
                group_size = ((group_size + 15) & ~15ULL) + sub_1800a9d90(geometry);
        }
        size = ((size + 15) & ~15ULL) + ((group_size + 15) & ~15ULL);
    }
    return (size + 15) & ~15ULL;
}

__declspec(noinline) Model* sub_1800a99b0(ModelCore* core) {
    return new (ModelStorageSize{CalcModelSize(core)}) Model(core);
}

Model* CreateModel(const EMD_HEADER* header, unsigned int flags) {
    if (!header || !dat_1805f7f08)
        return nullptr;
    ModelCore* core = sub_1800aa660(dat_1805f7f08, header, flags);
    return core ? sub_1800a99b0(core) : nullptr;
}

Model::Model(ModelCore* core)
    : m_core(core), m_unk08(-1), m_group_count(0), m_groups(nullptr), m_materials(nullptr),
      m_textures(nullptr), m_owns_textures(0) {
    if (!core)
        return;
    m_group_count = core->group_count;
    if (!m_group_count)
        return;

    auto addr = reinterpret_cast<std::uintptr_t>(this + 1);
    m_groups = reinterpret_cast<ModelGeometryGroup**>((addr + 7) & ~std::uintptr_t(7));
    addr = reinterpret_cast<std::uintptr_t>(m_groups + m_group_count);
    for (unsigned int i = 0; i < m_group_count; ++i) {
        auto* group = i < core->group_count ? core->groups[i] : nullptr;
        if (group) {
            addr = (addr + 15) & ~std::uintptr_t(15);
            m_groups[i] = ::new (reinterpret_cast<void*>(addr)) ModelGeometryGroup(group, -1);
            addr += sub_1800a9ba0(group);
        } else {
            m_groups[i] = nullptr;
        }
    }
}

Model::~Model() {
    if (m_textures) {
        if (m_owns_textures)
            m_textures->Uninstantiate();
        m_textures = nullptr;
    }
    m_owns_textures = 0;
    UnassignMaterial();
    if (m_groups) {
        for (unsigned int i = 0; i < m_group_count; ++i) {
            if (m_groups[i])
                m_groups[i]->~ModelGeometryGroup();
        }
    }
    if (m_core && dat_1805f7f08)
        sub_1800aa780(dat_1805f7f08, m_core);
}

int Model::FindGeometryGroupIndex(const char* name) const {
    return m_core ? m_core->FindGeometryGroupIndex(name) : -1;
}

const EmMaterialContainer* Model::GetMaterial() const {
    return m_materials ? m_materials->container : nullptr;
}

const EmTextureContainer* Model::GetTexture() const { return m_textures; }

__forceinline void Model::AssignMaterial(EmMaterialContainer* container, int owned) {
    UnassignMaterial();
    if (!container)
        return;
    m_materials = sub_1800a90f0(container, owned);
    if (!m_materials)
        return;

    const auto count = m_group_count;
    EmMaterialContainer* assigned = m_materials->container;
    for (std::size_t i = 0; i < count; ++i) {
        if (m_groups[i] && !sub_1800aa520(m_groups[i], &assigned))
            break;
    }
}

__declspec(noinline) void Model::UnassignMaterial() {
    auto* materials = m_materials;
    if (materials) {
        if (materials->material_data)
            sub_1800a0510(materials->material_data);
        if (materials->container && materials->owns_container) {
            EmMaterialContainer::Impl::Release(materials->container);
            materials->container = nullptr;
        }
        xgHeapFree(materials);
        m_materials = nullptr;
    }
}

void Model::AssignTexture(EmTextureContainer* container, int owned) {
    if (m_textures) {
        if (m_owns_textures)
            m_textures->Uninstantiate();
        m_textures = nullptr;
    }
    m_textures = container;
    m_owns_textures = owned;
}

void Model::UnassignTexture() {
    if (m_textures) {
        if (m_owns_textures)
            m_textures->Uninstantiate();
        m_textures = nullptr;
    }
    m_owns_textures = 0;
}

Model* DuplicateModel(Model* model) {
    if (!model)
        return nullptr;
    ModelCore* core = model->m_core;
    if (!core)
        return nullptr;
    Model* copy = sub_1800a99b0(core);
    if (!copy)
        return nullptr;

    _InterlockedIncrement(&core->ref_count);
    const unsigned int group_count = copy->m_group_count;
    for (unsigned int i = 0; i < group_count; ++i) {
        auto* target = i < copy->m_group_count ? copy->m_groups[i] : nullptr;
        const auto* source = i < model->m_group_count ? model->m_groups[i] : nullptr;
        if (target && source)
            target->unk18 = source->unk18;
    }
    copy->AssignMaterial(model->m_materials ? model->m_materials->container : nullptr, 0);
    copy->AssignTexture(model->m_textures, 0);
    return copy;
}

}  // namespace Eva
}  // namespace XG
