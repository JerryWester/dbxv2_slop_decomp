#include "GE/DrawUtil.h"

namespace XG {
namespace GE {

// GUESS: success is 1 for CreateTeapot.
static const ErrorCode kCreateOk = static_cast<ErrorCode>(1);

void DrawUtil::ReleaseShape(ShapeData* shape) {
    if (shape) delete shape;
}

void DrawUtil::DrawLine(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color) {
    DrawLine(device, a, b, color, color);
}

// The one-color form ignores the device and z it is given (as the original
// does) and goes through the global device with z 0.
void DrawUtil::DrawLine2D(DeviceWin32Dx11&, const Vector4& a, const Vector4& b, Color color, float) {
    DrawLine2D(a, b, color, color, 0.0f);
}

void DrawUtil::DrawMeshTeapot(DeviceWin32Dx11& device, float size, unsigned int slices) {
    ShapeData* shape;
    if (CreateTeapot(shape, size, slices) == kCreateOk) {
        ShapeData* teapot = shape;
        DrawMeshTeapot(device, teapot);
        ReleaseShape(teapot);
    }
}

void DrawUtil::SetGeDevice(DeviceWin32Dx11* device) { m_device = device; }

void DrawUtil::DrawLine(const Vector4& a, const Vector4& b, Color color) {
    if (m_device) DrawLine(*m_device, a, b, color);
}
void DrawUtil::DrawLine(const Vector4& a, const Vector4& b, Color color_a, Color color_b) {
    if (m_device) DrawLine(*m_device, a, b, color_a, color_b);
}
void DrawUtil::DrawTriangle(const Vector4& a, const Vector4& b, const Vector4& c, Color color) {
    if (m_device) DrawTriangle(*m_device, a, b, c, color);
}
void DrawUtil::DrawBox(const Vector4& center, float x, float y, float z, Color color) {
    if (m_device) DrawBox(*m_device, center, x, y, z, color);
}
void DrawUtil::DrawCube(const Vector4& center, float size, Color color) {
    if (m_device) DrawCube(*m_device, center, size, color);
}
void DrawUtil::DrawRing(const Vector4& center, const Vector4& axis, const Vector4& radius, Color color) {
    if (m_device) DrawRing(*m_device, center, axis, radius, color);
}
void DrawUtil::DrawSphere(const Vector4& center, float radius, Color color) {
    if (m_device) DrawSphere(*m_device, center, radius, color);
}
void DrawUtil::DrawPyramid(const Vector4& base, const Vector4& top, float size, Color color) {
    if (m_device) DrawPyramid(*m_device, base, top, size, color);
}
void DrawUtil::DrawCone(const Vector4& base, const Vector4& top, float radius_base, float radius_top, Color color) {
    if (m_device) DrawCone(*m_device, base, top, radius_base, radius_top, color);
}
void DrawUtil::DrawAxis(float size) {
    if (m_device) DrawAxis(*m_device, size);
}
void DrawUtil::DrawGrid(unsigned int count, float size, Color color, Color axis_color) {
    if (m_device) DrawGrid(*m_device, count, size, color, axis_color);
}
void DrawUtil::DrawMeshCube(const Vector4& center, float size) {
    if (m_device) DrawMeshCube(*m_device, center, size);
}
void DrawUtil::DrawMeshSphere(const Vector4& center, float radius, unsigned int slices) {
    if (m_device) DrawMeshSphere(*m_device, center, radius, slices);
}
void DrawUtil::DrawLine2D(const Vector4& a, const Vector4& b, Color color, float z) {
    if (m_device) DrawLine2D(*m_device, a, b, color, z);
}
void DrawUtil::DrawLine2D(const Vector4& a, const Vector4& b, Color color_a, Color color_b, float z) {
    if (m_device) DrawLine2D(*m_device, a, b, color_a, color_b, z);
}
void DrawUtil::DrawRect2D(const Vector4& rect, Color color, float z) {
    if (m_device) DrawRect2D(*m_device, rect, color, z);
}
void DrawUtil::DrawFillRect2D(const Vector4& rect, Color color, float z) {
    if (m_device) DrawFillRect2D(*m_device, rect, color, z);
}
void DrawUtil::DrawFillRect2D(const Vector4& rect, const Color colors[4], float z) {
    if (m_device) DrawFillRect2D(*m_device, rect, colors, z);
}
void DrawUtil::DrawDecalRect2D(const Vector4& rect, const Vector4& uv, float z) {
    if (m_device) DrawDecalRect2D(*m_device, rect, uv, z);
}
void DrawUtil::DrawDecalRect2D(const Vector4& rect, const Vector4& uv, Color color, float z) {
    if (m_device) DrawDecalRect2D(*m_device, rect, uv, color, z);
}
void DrawUtil::DrawDecalRect2D(const Vector4& rect, const Vector4& uv, const Color colors[4], float z) {
    if (m_device) DrawDecalRect2D(*m_device, rect, uv, colors, z);
}

}  // namespace GE
}  // namespace XG
