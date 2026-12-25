#pragma once
// Material callbacks of the DynToon library. Header-inline: the module that
// registers them carries its own copy (DBXV2: Common::ModelResourceBase).
// The class names come from the RTTI.
#include "DynToon/DynToonLightInterface.h"
#include "DynToon/DynToonLightSource.h"
#include "DynToon/DynToonMaterialBlockMapper.h"
#include "DynToon/DynToonRUController.h"
#include "Eva/EmMaterial.h"

namespace XG {
namespace DynToon {

// Binds the toon texture of a controller and tells the shader which toon
// block the material uses.
class DynToonTextureSettingMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    explicit DynToonTextureSettingMCbFunctor(DynToonRUController* controller) : m_controller(controller) {}

    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) {
        if (m_controller != nullptr && m_controller->IsPrepared()) {
            unsigned int block = 0xffffffff;
            if (material != nullptr) DynToonMaterialBlockMapper::GetAssignedBlockIndexFromMaterial(&block, material);
            m_controller->SetTexture(context);
            m_controller->SetShaderParameter(context, block);
        }
    }

    DynToonRUController* m_controller;  // +0x08
};

// Applies a light source to the shader: its toon texture goes to sampler
// SLOT, its colours and the position in model space to the constants.
template <unsigned int SLOT>
class DynToonLightApplyingMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    // GUESS: the arguments. The only caller found passes no light and the
    // identity matrix.
    DynToonLightApplyingMCbFunctor(const IDynToonLightSource* light, const Eva::EmMatrix& world);

    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) {
        if (m_light != nullptr && m_light->IsApplicable()) {
            const DynToonRUController* controller = m_light->GetDynToonRUController();
            if (controller != nullptr && controller->IsPrepared()) controller->SetTexture(context, SLOT);
            DynToonLightInterface::GetInstancePtr()->ApplyShaderConstants(context, m_light, &m_position);
        }
    }

    const IDynToonLightSource* m_light;  // +0x08
    Eva::EmVector m_position;            // +0x10 in the space of the model
};

}  // namespace DynToon
}  // namespace XG
