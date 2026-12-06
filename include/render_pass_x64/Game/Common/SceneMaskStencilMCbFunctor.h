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
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material) {
        Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
        context->SetStencilObjectModeEnable(1);
        gdc->SetStencilBufferState(1);
        gdc->SetStencilTestFunc(0x80, (Eva::EmCmpType)6, 0x80, 0);
        gdc->SetStencilOperation((Eva::EmStencilOp)1, (Eva::EmStencilOp)1, (Eva::EmStencilOp)1);
    }
};

class SceneMaskStencilResetMCbFunctor : public Eva::IEmMaterialCallbackFunctor {
public:
    SceneMaskStencilResetMCbFunctor() {}
    virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material);  // sub_1800242d0
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
