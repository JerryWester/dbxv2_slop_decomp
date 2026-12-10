#include "Eva/EmMaterialContainer.h"
#include "Eva/EmDrawContext.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

EmMaterialContainer* EmCommonMaterial::s_pMC = nullptr;

EmMaterialContainer* EmCommonMaterial::GetInstance() {
    if (!s_pMC) {
        s_pMC = XG_NEW EmMaterialContainer(nullptr);
    }
    return s_pMC;
}

void EmCommonMaterial::Initialize() {
    if (!s_pMC) {
        s_pMC = XG_NEW EmMaterialContainer(nullptr);
    }
}

EmResult EmCommonMaterial::Create(EmTechniqueContainer* techniques) {
    EmMaterialContainer* mc = GetInstance();
    mc->m_impl->ReleaseResource();
    mc->m_impl->m_materials.Reserve(0x200);
    int count = static_cast<int>(techniques->m_techniques.m_count);
    for (int i = 0; i < count; ++i) {
        const char* name = techniques->m_techniques[i]->m_name;
        EmResult res = mc->CreateAddMaterial(name, name);
        if (res != static_cast<EmResult>(0)) {
            return res;
        }
    }
    return static_cast<EmResult>(0);
}

void EmCommonMaterial::Finalize() {
    if (s_pMC) {
        s_pMC->m_impl->ReleaseResource();
        if (s_pMC) {
            delete s_pMC;
        }
        s_pMC = nullptr;
    }
}

}  // namespace Eva
}  // namespace XG
