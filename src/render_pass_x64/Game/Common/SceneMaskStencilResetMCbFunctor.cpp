#include "Game/Common/SceneMaskStencilMCbFunctor.h"

namespace XG {
namespace Game {
namespace Common {

void SceneMaskStencilResetMCbFunctor::Call(Eva::EmDrawContext* context,
                                           Eva::EmMaterial*, Eva::EmMaterialCallbackId) {
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    gdc->SetStencilBufferState(0);
    gdc->SetStencilTestFunc(0, (Eva::EmCmpType)8, ~0u, ~0u);
    gdc->SetStencilOperation((Eva::EmStencilOp)1, (Eva::EmStencilOp)1,
                             (Eva::EmStencilOp)1);
    context->SetStencilObjectModeEnable(0);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
