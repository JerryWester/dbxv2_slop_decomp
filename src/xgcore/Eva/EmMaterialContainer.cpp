#include "Eva/EmMaterialContainer.h"
#include <intrin.h>
#include <string.h>
#include <array>

namespace XG {
namespace Eva {

enum EmResult : int {};

class EmTechniqueNameMap {
public:
    static EmTechniqueNameMap* GetInstance();
    int QueryKeyData(const void** key, unsigned int* size, unsigned int key_id, const char* name,
                     const std::array<unsigned char, 16>* hash) const;
};

struct EmMaterialContainerIdTable {
    void Remove(unsigned int id);  // sub_180030460
};

class EmMaterialContainerList {
public:
    void* m_unk00;
    EmMaterialContainerIdTable m_ids;  // 0x08

    static EmMaterialContainerList* m_pInstance;
};

// ---- Impl ----

void EmMaterialContainer::Impl::Release(EmMaterialContainer* container) {
    if (!container) return;
    Impl* impl = container->m_impl;
    if (impl && impl->m_ref > 0 && impl->SubRef() <= 0) {
        EmMaterialContainerList* list = EmMaterialContainerList::m_pInstance;
        if (list && impl->m_list_id) list->m_ids.Remove(impl->m_list_id);
        delete container;
    }
}

int EmMaterialContainer::Impl::AddRef() {
    _InterlockedIncrement((volatile long*)&m_ref);
    return m_ref;
}

int EmMaterialContainer::Impl::SubRef() {
    _InterlockedDecrement((volatile long*)&m_ref);
    return m_ref;
}

void EmMaterialContainer::Impl::ReleaseResource() {
    unsigned int count = m_materials.m_count;
    for (unsigned int i = 0; i < count; ++i) {
        m_materials[i]->Release();
        if (m_materials[i]) {
            m_materials[i]->Uninstantiate();
            m_materials[i] = nullptr;
        }
    }
    m_materials.Reserve(1);
    m_materials.m_count = 0;
    m_unk20 = nullptr;
    m_unk28 = nullptr;
    m_unk30 = nullptr;
}

// ---- EmMaterialContainer ----

EmMaterialContainer::~EmMaterialContainer() { delete m_impl; }

EmResult EmMaterialContainer::Create(const EMM_HEADER* header, const char* name) {
    EmResult result = Create(header);
    if (result == 0 && Impl::s_pCbOnCreate) Impl::s_pCbOnCreate->OnCreate(this, header, name);
    return result;
}

void EmMaterialContainer::Release() { m_impl->ReleaseResource(); }

void EmMaterialContainer::Reserve(unsigned int capacity) { m_impl->m_materials.Reserve(capacity); }

static __forceinline int findIndex(const EmMaterialContainer* container, const char* name) {
    for (int i = container->m_impl->m_materials.m_count - 1; i >= 0; --i)
        if (_stricmp(container->m_impl->m_materials[i]->m_material->m_name, name) == 0) return i;
    return -1;
}

int EmMaterialContainer::GetIndex(const char* name) const { return findIndex(this, name); }

const EmMaterial* EmMaterialContainer::GetMaterial(int index) const {
    if (index < 0 || index >= GetSize()) return nullptr;
    return m_impl->m_materials[index]->m_material;
}

int EmMaterialContainer::GetSize() const { return m_impl->m_materials.m_count; }

EmMaterialPriority EmMaterialContainer::GetPriorityUser(int index) const {
    EmMaterialPriority priority;
    if (index >= 0 && index < (int)m_impl->m_materials.m_count)
        priority.value = m_impl->m_materials[index]->m_material->m_tech_index;
    return priority;
}

int EmMaterialContainer::IsValidVertexFormat() const {
    int result = 1;
    for (int i = 0, count = GetSize(); i < count; i++) {
        const EmMaterial* material = GetMaterial(i);
        unsigned int fvf = material->m_fvf_flag;
        unsigned int required = 0;
        EmTechnique* technique = EmTechniqueContainer::GetInstance()->m_techniques.m_data[material->m_tech_index];
        if (technique) required = technique->m_vertex_shader->m_fvf_flag;
        result = (required & ~(fvf & ~0x8000u)) == 0;
        if (!result) break;
    }
    return result;
}

void EmMaterialContainer::EditTechnique(int index, int technique) {
    m_impl->m_materials[index]->EditTechnique(technique);
}

void EmMaterialContainer::EditTechniqueWithKey(int index, unsigned int key_id, const void* key, unsigned int size) {
    m_impl->m_materials[index]->EditTechniqueWithKey(key_id, key, size);
}

void EmMaterialContainer::ResetTechnique(int index) { m_impl->m_materials[index]->ResetTechnique(); }

void EmMaterialContainer::CopyMaterial(const EmMaterial* material) {
    int index = findIndex(this, material->m_name);
    if (index < 0) return;
    if (material->m_tech_config.has_key) {
        const void* key = nullptr;
        unsigned int size = 0;
        if (!EmTechniqueNameMap::GetInstance()->QueryKeyData(
                &key, &size, material->m_tech_config.key_id, material->m_tech_name,
                reinterpret_cast<const std::array<unsigned char, 16>*>(material->m_tech_config.hash)))
            return;
        m_impl->m_materials[index]->EditTechniqueWithKey(material->m_tech_config.key_id, key, size);
    } else {
        if ((int)material->m_tech_index < 0) return;
        m_impl->m_materials[index]->EditTechnique(material->m_tech_index);
    }
    m_impl->GetMaterial(index)->CopyMaterial(material);
}

void EmMaterialContainer::ApplyMaterial(EmDrawContext* context, int index, unsigned int flags) {
    EmMaterial* material = m_impl->m_materials[index]->m_material;
    EmTechniqueContainer::GetInstance()->m_techniques.m_data[material->m_tech_index]->ApplyTechnique(context);
    material->m_driver_chain.Apply(context, flags);
}

}  // namespace Eva
}  // namespace XG
