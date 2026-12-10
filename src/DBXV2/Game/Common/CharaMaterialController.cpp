#include "Game/Common/CharaMaterialController.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

inline void CharaMaterialController::ResetSlot(int index) {
    if (index >= 0 && static_cast<unsigned int>(index) < 8u) {
        m_slots[index].Reset();
        m_bits08.reset(index);
    }
}

CharaMaterialController::~CharaMaterialController() {
    Eva::EmMaterialContainer* mc = m_holder158.GetMaterialContainer();
    for (int i = 0; i < mc->GetSize(); ++i) {
        Eva::EmMaterial* mat = mc->GetMaterial(i);
        mat->UnregisterCallback(static_cast<Eva::EmMaterialCallbackId>(1), m_callback);
    }
    if (m_unk168 != nullptr) {
        Eva::EmMaterialContainer* mc2 = m_container150;
        for (int i = 0; i < mc2->GetSize(); ++i) {
            Eva::EmMaterial* mat = mc2->GetMaterial(i);
            mat->UnregisterCallback(static_cast<Eva::EmMaterialCallbackId>(1), m_callback);
        }
    }
    if (m_callback != nullptr) {
        delete m_callback;
        m_callback = nullptr;
    }
    for (int i = 0; i < 8; ++i) {
        ResetSlot(i);
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
