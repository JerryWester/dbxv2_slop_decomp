#pragma once
// Shared orthographic pixel-to-clip matrix helper (DrawRectangle / DynToon /
// GrassActionManager / GameRenderPass / PortraitManager / CommonSceneShadow).
#include "Eva/EmMath.h"

namespace XG {
namespace RenderPass {

__forceinline void SetOrthoOffCenterLH(Eva::EmMatrix& m, float left, float right, float bottom, float top, float znear,
                                       float zfar) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    float w = right - left;
    float h = top - bottom;
    float d = zfar - znear;
    m.m[0][0] = 2.0f / w;
    m.m[1][1] = 2.0f / h;
    m.m[2][2] = 1.0f / d;
    m.m[3][0] = -(left + right) / w;
    m.m[3][1] = -(top + bottom) / h;
    m.m[3][2] = -znear / d;
}

}  // namespace RenderPass
}  // namespace XG
