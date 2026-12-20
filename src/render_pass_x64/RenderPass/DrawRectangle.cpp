// XG::RenderPass rectangle helpers: draw a textured quad in screen pixels
// with a full-screen orthographic projection, and the default viewport.
#include "RenderPass/RenderPass.h"
#include <xmmintrin.h>
#include "Afx/IFramework.h"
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

struct RectUV2Vertex {
    float x, y, z;
    float u0, v0;
    float u1, v1;
};

struct PosVertex {
    float x, y, z;
};

struct ColorVertex {
    float x, y, z;
    unsigned int color;
};

__forceinline void SetVertex(RectVertex& vertex, float x, float y, float u, float v) {
    vertex.x = x;
    vertex.y = y;
    vertex.z = 0.0f;
    vertex.u = u;
    vertex.v = v;
}

__forceinline void SetUV2Vertex(RectUV2Vertex& vertex, float x, float y, float u0, float v0, float u1, float v1) {
    vertex.x = x;
    vertex.y = y;
    vertex.z = 0.0f;
    vertex.u0 = u0;
    vertex.v0 = v0;
    vertex.u1 = u1;
    vertex.v1 = v1;
}

__forceinline void SetPosVertex(PosVertex& vertex, float x, float y, float z) {
    vertex.x = x;
    vertex.y = y;
    vertex.z = z;
}

__forceinline void SetColorVertex(ColorVertex& vertex, float x, float y, unsigned int color) {
    vertex.x = x;
    vertex.y = y;
    vertex.z = 0.0f;
    vertex.color = color;
}

__forceinline void SetOrthoOffCenterLH(EmMatrix& m, float left, float right, float bottom, float top, float znear,
                                       float zfar) {
    const EmMatrix& identity = EmMathConst::mIdentity;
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
    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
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
    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 2, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectVertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleBaseUV2Scale1(EmDrawContext* context, float screen_width, float screen_height, float width,
                                float height, float x, float y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float right = x + width;
    float bottom = y + height;
    RectUV2Vertex* vertices = static_cast<RectUV2Vertex*>(device->AllocCommandBuffer(sizeof(RectUV2Vertex) * 4, 0x10));
    float u = 1.0f;
    float v = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(u, v);
    }
    SetUV2Vertex(vertices[0], x, y, 0.0f, 0.0f, 0.0f, 0.0f);
    SetUV2Vertex(vertices[1], x, bottom, 0.0f, 1.0f, 0.0f, v);
    SetUV2Vertex(vertices[2], right, y, 1.0f, 0.0f, u, 0.0f);
    SetUV2Vertex(vertices[3], right, bottom, 1.0f, 1.0f, u, v);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 7, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectUV2Vertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleBaseUV2Scale2(EmDrawContext* context, float screen_width, float screen_height, float width,
                                float height, float x, float y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float right = x + width;
    float bottom = y + height;
    RectUV2Vertex* vertices = static_cast<RectUV2Vertex*>(device->AllocCommandBuffer(sizeof(RectUV2Vertex) * 4, 0x10));
    float u = 1.0f;
    float v = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(u, v);
    }
    SetUV2Vertex(vertices[0], x, y, 0.0f, 0.0f, 0.0f, 0.0f);
    SetUV2Vertex(vertices[1], x, bottom, 0.0f, v, 0.0f, v);
    SetUV2Vertex(vertices[2], right, y, u, 0.0f, u, 0.0f);
    SetUV2Vertex(vertices[3], right, bottom, u, v, u, v);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 7, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectUV2Vertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleBaseUV2Scale2LowRez(EmDrawContext* context, float screen_width, float screen_height, float width,
                                      float height, float x, float y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float right = x + width;
    float bottom = y + height;
    RectUV2Vertex* vertices = static_cast<RectUV2Vertex*>(device->AllocCommandBuffer(sizeof(RectUV2Vertex) * 4, 0x10));
    float u0 = 1.0f;
    float v0 = 1.0f;
    float u1 = 1.0f;
    float v1 = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(u1, v1);
        if (GetRenderLodLowRezEnable()) {
            u0 = u1;
            v0 = v1;
        }
    }
    SetUV2Vertex(vertices[0], x, y, 0.0f, 0.0f, 0.0f, 0.0f);
    SetUV2Vertex(vertices[1], x, bottom, 0.0f, v0, 0.0f, v1);
    SetUV2Vertex(vertices[2], right, y, u0, 0.0f, u1, 0.0f);
    SetUV2Vertex(vertices[3], right, bottom, u0, v0, u1, v1);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 7, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectUV2Vertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleBaseZTest(EmDrawContext* context, float screen_width, float screen_height, float width, float height,
                            float x, float y, EmCmpType cmp) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZTestFunc(cmp);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, x, y, 1, 0);
    device->SetZTestFunc((EmCmpType)4);
}

void DrawRectangleBaseZTestWrite(EmDrawContext* context, float screen_width, float screen_height, float width,
                                 float height, float x, float y, EmCmpType cmp) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZTestFunc(cmp);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, x, y, 1, 1);
    device->SetZTestFunc((EmCmpType)4);
}

void DrawRectangleBaseZWrite(EmDrawContext* context, float screen_width, float screen_height, float width, float height,
                             float x, float y) {
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZTestFunc((EmCmpType)8);
    DrawRectangleBaseDepthControl(context, screen_width, screen_height, width, height, x, y, 1, 1);
    device->SetZTestFunc((EmCmpType)4);
}

void DrawRectangleColor(EmDrawContext* context, float screen_width, float screen_height, float width, float height,
                        float /*x*/, float /*y*/, unsigned int color) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    ColorVertex* vertices = static_cast<ColorVertex*>(device->AllocCommandBuffer(sizeof(ColorVertex) * 4, 0x10));
    SetColorVertex(vertices[0], 0.0f, 0.0f, color);
    SetColorVertex(vertices[1], 0.0f, height, color);
    SetColorVertex(vertices[2], width, 0.0f, color);
    SetColorVertex(vertices[3], width, height, color);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 1, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(ColorVertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleFine(EmDrawContext* context, float screen_width, float screen_height, float x0, float y0, float x1,
                       float y1, float x2, float y2, float x3, float y3, float u0, float v0, float u1, float v1,
                       float u2, float v2, float u3, float v3, float offset_x, float offset_y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    RectVertex* vertices = static_cast<RectVertex*>(device->AllocCommandBuffer(sizeof(RectVertex) * 4, 0x10));
    float su = 1.0f;
    float sv = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(su, sv);
    }
    SetVertex(vertices[0], x0 + offset_x, y0 + offset_y, u0 * su, v0 * sv);
    SetVertex(vertices[1], x1 + offset_x, y1 + offset_y, u1 * su, v1 * sv);
    SetVertex(vertices[2], x2 + offset_x, y2 + offset_y, u2 * su, v2 * sv);
    SetVertex(vertices[3], x3 + offset_x, y3 + offset_y, u3 * su, v3 * sv);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 2, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectVertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleOffsetUV(EmDrawContext* context, float screen_width, float screen_height, float width, float height,
                           float offset_u, float offset_v, float x, float y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float right = x + width;
    float bottom = y + height;
    RectUV2Vertex* vertices = static_cast<RectUV2Vertex*>(device->AllocCommandBuffer(sizeof(RectUV2Vertex) * 4, 0x10));
    float du = offset_u / width;
    float dv = offset_v / height;
    float u = 1.0f;
    float v = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(u, v);
    }
    SetUV2Vertex(vertices[0], x, y, 0.0f, 0.0f, du, dv);
    SetUV2Vertex(vertices[1], right, y, u, 0.0f, du, dv);
    SetUV2Vertex(vertices[2], x, bottom, 0.0f, v, du, dv);
    SetUV2Vertex(vertices[3], right, bottom, u, v, du, dv);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 7, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectUV2Vertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectangleOffsetUVEdge(EmDrawContext* context, float screen_width, float screen_height, float width,
                               float height, float offset_u, float offset_v, float x, float y) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    float du = offset_u / 1280.0f;
    float dv = offset_v / (Afx::IFramework::GetInstance()->GetAspectRatio() > 1.5f ? 720.0f : 960.0f);
    float right = x + width;
    float bottom = y + height;
    RectUV2Vertex* vertices = static_cast<RectUV2Vertex*>(device->AllocCommandBuffer(sizeof(RectUV2Vertex) * 4, 0x10));
    float u = 1.0f;
    float v = 1.0f;
    if (GetLodViewportTextureEnable()) {
        GetLodViewportScale(u, v);
    }
    SetUV2Vertex(vertices[0], x, y, 0.0f, 0.0f, du, dv);
    SetUV2Vertex(vertices[1], x, bottom, 0.0f, v, du, dv);
    SetUV2Vertex(vertices[2], right, y, u, 0.0f, du, dv);
    SetUV2Vertex(vertices[3], right, bottom, u, v, du, dv);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 7, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(RectUV2Vertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectanglePosition(EmDrawContext* context, float screen_width, float screen_height, float width, float height) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    PosVertex* vertices = static_cast<PosVertex*>(device->AllocCommandBuffer(sizeof(PosVertex) * 4, 0x10));
    SetPosVertex(vertices[0], 0.0f, 0.0f, 0.0f);
    SetPosVertex(vertices[1], 0.0f, height, 0.0f);
    SetPosVertex(vertices[2], width, 0.0f, 0.0f);
    SetPosVertex(vertices[3], width, height, 0.0f);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 0, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(PosVertex));
    device->SetZBufferState(1, 1);
    device->SetCullMode((EmCullMode)2);
}

void DrawRectanglePositionDepth(EmDrawContext* context, float screen_width, float screen_height, float width,
                                float height, float depth, int z_enable, int z_write) {
    EmShaderContext* shader = context->GetShaderContext();
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->SetZBufferState(z_enable, z_write);
    device->SetCullMode((EmCullMode)0);
    shader->SetFixProjectionXEnable(0, nullptr, 1);

    PosVertex* vertices = static_cast<PosVertex*>(device->AllocCommandBuffer(sizeof(PosVertex) * 4, 0x10));
    SetPosVertex(vertices[0], 0.0f, 0.0f, depth);
    SetPosVertex(vertices[1], 0.0f, height, depth);
    SetPosVertex(vertices[2], width, 0.0f, depth);
    SetPosVertex(vertices[3], width, height, depth);

    EmMatrix m;
    SetOrthoOffCenterLH(m, 0.0f, screen_width, screen_height, 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 0, -1);
    device->DrawPrimitiveDirect((EmPrimitiveType)5, 2, vertices, sizeof(PosVertex));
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
