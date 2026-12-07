#pragma once
// XG::DynToon::DynToonPropertyBundle: a toon source (a DynToon container or an
// EmTextureContainer) together with the rendering unit controller that draws it.
#include "XG/Api.h"
#include "DynToon/DynToonRUController.h"

namespace XG {
namespace Eva { class EmTextureContainer; }
namespace DynToon {
class DynToonContainer;

class RENDERPASS_API DynToonPropertyBundle {
public:
    DynToonPropertyBundle() : m_dyn_toon_container(nullptr), m_em_texture_container(nullptr), m_controller(nullptr) {}

    DynToonContainer* GetDynToonContainer() { return m_dyn_toon_container; }
    Eva::EmTextureContainer* GetEmTextureContainer() { return m_em_texture_container; }
    DynToonRUController* GetDynToonRUController() { return m_controller; }

private:
    void setDynToonContainer(DynToonContainer* container) { m_dyn_toon_container = container; }
    void setEmTextureContainer(Eva::EmTextureContainer* container) { m_em_texture_container = container; }
    void setDynToonRUController(DynToonRUController* controller) { m_controller = controller; }
    void setDefaultDynToonRUController() { m_controller = &m_default_controller; }

    DynToonContainer* m_dyn_toon_container;         // 0x00
    Eva::EmTextureContainer* m_em_texture_container; // 0x08
    DynToonRUController m_default_controller;       // 0x10
    DynToonRUController* m_controller;              // 0x28

    friend class DynToonUtil;
};

}  // namespace DynToon
}  // namespace XG
