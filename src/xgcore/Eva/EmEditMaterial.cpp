#include "Eva/EmMaterialContainer.h"
#include "Eva/EmTechniqueNameMap.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Eva {

namespace {

inline __forceinline int findTechniqueIndex(EmTechniqueContainer* tc, const char* name) {
    for (int i = static_cast<int>(tc->m_techniques.m_count) - 1; i >= 0; --i) {
        if (_stricmp(tc->m_techniques[i]->m_name, name) == 0) {
            return i;
        }
    }
    return -1;
}

inline void uninstantiateMaterial(EmMaterial* mat) {
    typedef void (*UninstantiateFn)(EmMaterial*);
    UninstantiateFn* vtable = *reinterpret_cast<UninstantiateFn**>(mat);
    vtable[0](mat);
}

}  // namespace

inline EmEditMaterial::EmEditMaterial(void* allocator) {
    (void)allocator;
    m_variants.m_data = static_cast<EmMaterial**>(XG_NEW EmMaterial*[1]);
    m_variants.m_capacity = 1;
    m_variants.m_count = 0;
    m_material = nullptr;
}

inline EmEditMaterial::~EmEditMaterial() {
    if (m_variants.m_data) {
        ::operator delete(m_variants.m_data);
    }
}

EmEditMaterial* EmEditMaterial::Instantiate(const char* file, int line, const char* name, void* allocator) {
    return new (file, line, name) EmEditMaterial(allocator);
}

EmResult EmEditMaterial::Create(const EMM_MATERIAL_INFO* info, int unk) {
    return Create(info, nullptr, unk);
}

void EmEditMaterial::EditTechniqueWithKey(unsigned int key_id, const void* key, unsigned int size) {
    EmTechniqueNameMap* names = EmTechniqueNameMap::GetInstance();
    const char* tech_name = nullptr;
    if (!names->QueryTechniqueName(&tech_name, nullptr, key_id, key, size)) {
        EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
        int idx = findTechniqueIndex(techniques, "White");
        EditTechnique(idx);
        return;
    }

    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    int tech_idx = findTechniqueIndex(techniques, tech_name);
    int count = static_cast<int>(m_variants.m_count);
    int found = -1;
    for (int i = 0; i < count; ++i) {
        if (static_cast<int>(m_variants[i]->m_tech_index) == tech_idx &&
            m_variants[i]->m_tech_config.has_key != 0) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        Create(m_material->m_name, key_id, key, size, m_material->m_unk74);
    } else {
        m_material = m_variants[found];
    }
}

void EmEditMaterial::EditTechnique(int technique) {
    int count = static_cast<int>(m_variants.m_count);
    int found = -1;
    for (int i = 0; i < count; ++i) {
        if (static_cast<int>(m_variants[i]->m_tech_index) == technique &&
            m_variants[i]->m_tech_config.has_key == 0) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        EmTechniqueContainer* tc = EmTechniqueContainer::GetInstance();
        Create(m_material->m_name, tc->m_techniques[technique]->m_name, m_material->m_unk74);
    } else {
        m_material = m_variants[found];
    }
}

void EmEditMaterial::Release() {
    unsigned int count = m_variants.m_count;
    for (unsigned int i = 0; i < count; ++i) {
        EmMaterial* mat = m_variants[i];
        mat->m_tech_config.has_key = 0;
        mat->m_tech_config.key_id = 0;
        memset(mat->m_tech_config.hash, 0, sizeof(mat->m_tech_config.hash));
        mat->m_driver_chain.Release();
        if (m_variants[i]) {
            uninstantiateMaterial(m_variants[i]);
            m_variants[i] = nullptr;
        }
    }
    m_variants.m_count = 0;
}

void EmEditMaterial::CopyMaterial(const EmMaterial* material) {
    m_material->CopyMaterial(material);
}

void EmEditMaterial::ApplyMaterial(EmDrawContext* context, unsigned int flags) {
    EmMaterial* mat = m_material;
    EmTechniqueContainer* tc = EmTechniqueContainer::GetInstance();
    tc->m_techniques.m_data[mat->m_tech_index]->ApplyTechnique(context);
    mat->m_driver_chain.Apply(context, flags);
}

}  // namespace Eva
}  // namespace XG
