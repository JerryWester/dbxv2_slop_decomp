// XG::RenderPass rectangle helpers: draw a textured quad in screen pixels
// with a full-screen orthographic projection, and the default viewport.
#include "RenderPass/RenderPass.h"
#include <xmmintrin.h>
#include "Eva/EmDrawContext.h"
#include "Eva/EmMath.h"
#include "Eva/EmShaderContext.h"
#include "Eva/EmVertexDeclaration.h"

namespace XG {
namespace RenderPass {

using namespace Eva;

namespace {

// A position and texture coordinate (20 bytes).
struct RectVertex {
    float x, y, z;
    float u, v;
};

__forceinline void SetVertex(RectVertex& vertex, float x, float y, float u, float v) {
    vertex.x = x;
    vertex.y = y;
    vertex.z = 0.0f;
    vertex.u = u;
    vertex.v = v;
}

}  // namespace

void DrawRectangleBase(EmDrawContext* context, float screen_width, float screen_height, float width, float height,
                       float x, float y) {
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, x, y, 0, 0);
}

void DrawRectangleBaseDebug(EmDrawContext* context, float screen_width, float screen_height, float width,
                            float height, float x, float y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float right = x + width;
    float bottom = y + height;
    RectVertex* vertices = static_cast<RectVertex*>(device->AllocCommandBuffer(sizeof(RectVertex) * 4, 0x10));
    SetVertex(vertices[0], x, y, 0.0f, 0.0f);
    SetVertex(vertices[1], x, bottom, 0.0f, 1.0f);
    SetVertex(vertices[2], right, y, 1.0f, 0.0f);
    SetVertex(vertices[3], right, bottom, 1.0f, 1.0f);

    // Pixels to clip space, transposed for the shader.
    float rw = 1.0f / screen_width;
    float rh = -1.0f / screen_height;
    EmMatrix m;
    const EmMatrix& identity = EmMathConst::mIdentity;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[0][0] = rw + rw;
    m.m[1][1] = rh + rh;
    m.m[2][2] = 1.0f;
    m.m[3][0] = -(rw * screen_width);
    m.m[3][1] = -(rh * screen_height);
    m.m[3][2] = -0.0f;
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 2, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectVertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleBaseDepthControl(EmDrawContext* context, float screen_width, float screen_height, float width,
                                   float height, float x, float y, int z_enable, int z_write) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(z_enable, z_write);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float right = x + width;
    float bottom = y + height;
    RectVertex* vertices = static_cast<RectVertex*>(device->AllocCommandBuffer(sizeof(RectVertex) * 4, 0x10));
    float u = 1.0f;
    float v = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(u, v);
    }
    SetVertex(vertices[0], x, y, 0.0f, 0.0f);
    SetVertex(vertices[1], x, bottom, 0.0f, v);
    SetVertex(vertices[2], right, y, u, 0.0f);
    SetVertex(vertices[3], right, bottom, u, v);

    // Pixels to clip space, transposed for the shader.
    float rw = 1.0f / screen_width;
    float rh = -1.0f / screen_height;
    EmMatrix m;
    const EmMatrix& identity = EmMathConst::mIdentity;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[0][0] = rw + rw;
    m.m[1][1] = rh + rh;
    m.m[2][2] = 1.0f;
    m.m[3][0] = -(rw * screen_width);
    m.m[3][1] = -(rh * screen_height);
    m.m[3][2] = -0.0f;
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 2, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectVertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void MakeDefaultViewport(EmViewportRange& viewport, unsigned int x, unsigned int y, unsigned int width,
                         unsigned int height) {
    viewport.height = height;
    viewport.x = x;
    viewport.y = y;
    viewport.width = width;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
}

}  // namespace RenderPass
}  // namespace XG
