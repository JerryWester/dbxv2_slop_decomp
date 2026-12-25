#pragma once
// Material callbacks that switch the scene-mask stencil test on and off.
// Defined in the class body, so each user gets a COMDAT copy; the linker kept
// SceneMaskStencilTest's from DecalManager and SceneMaskStencilReset's from an
// earlier object. Class names come from RTTI-free guesses (Ghidra labels).
#include "Eva/EmMaterial.h"

namespace XG {
namespace Game {
namespace Common {

class SceneMaskStencilTestMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    SceneMaskStencilTestMCbFunctor() {}
    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id) {
        Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
        context->SetStencilObjectModeEnable(1);
        gdc->SetStencilBufferState(1);
        gdc->SetStencilTestFunc(0x80, (Eva::EmCmpType)6, 0x80, 0);
        gdc->SetStencilOperation((Eva::EmStencilOp)1, (Eva::EmStencilOp)1, (Eva::EmStencilOp)1);
    }
};

// GUESS: name and field. Defined in GameRenderPassTasks.
class SceneMaskStencilApplyingMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    explicit SceneMaskStencilApplyingMCbFunctor(int chara) : m_chara(chara) {}
    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);  // sub_180024230

private:
    int m_chara;  // 0x08 GUESS: 1 where characters are drawn, 0 for the stage
};

class SceneMaskStencilResetMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    SceneMaskStencilResetMCbFunctor() {}
    virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);  // sub_1800242d0
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
