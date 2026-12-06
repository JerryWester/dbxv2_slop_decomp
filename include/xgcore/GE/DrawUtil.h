#pragma once
#include "XG/Api.h"
#include "XG/Math.h"
#include "XG/ErrorCode.h"
#include "GE/Device.h"

namespace XG {
namespace GE {

// Debug drawing. Every primitive has a form that takes the device and one
// that uses the device set with SetGeDevice (and does nothing without one).
class XGCORE_API DrawUtil {
public:
    class ShapeData {
    public:
        virtual ~ShapeData();
    };

    static void SetGeDevice(DeviceWin32Dx11* device);

    static void PerspectiveLH(Matrix4& out, float l, float r, float b, float t, float zn, float zf);
    static void PerspectiveFovLH(Matrix4& out, float fov, float aspect, float zn, float zf);
    static void LookAtLH(Matrix4& out, const Vector4& eye, const Vector4& at, Vector4& up);

    static void DrawLine(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color);
    static void DrawLine(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color_a, Color color_b);
    static void DrawTriangle(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, const Vector4& c,
                             Color color);
    static void DrawBox(DeviceWin32Dx11& device, const Vector4& center, float x, float y, float z, Color color);
    static void DrawCube(DeviceWin32Dx11& device, const Vector4& center, float size, Color color);
    static void DrawRing(DeviceWin32Dx11& device, const Vector4& center, const Vector4& axis, const Vector4& radius,
                         Color color);
    static void DrawSphere(DeviceWin32Dx11& device, const Vector4& center, float radius, Color color);
    static void DrawPyramid(DeviceWin32Dx11& device, const Vector4& base, const Vector4& top, float size,
                            Color color);
    static void DrawCone(DeviceWin32Dx11& device, const Vector4& base, const Vector4& top, float radius_base,
                         float radius_top, Color color);
    static void DrawAxis(DeviceWin32Dx11& device, float size);
    static void DrawGrid(DeviceWin32Dx11& device, unsigned int count, float size, Color color, Color axis_color);
    static void DrawMeshCube(DeviceWin32Dx11& device, const Vector4& center, float size);
    static void DrawMeshSphere(DeviceWin32Dx11& device, const Vector4& center, float radius, unsigned int slices);
    static void DrawMeshTeapot(DeviceWin32Dx11& device, float size, unsigned int slices);
    static void DrawMeshTeapot(DeviceWin32Dx11& device, ShapeData* shape);
    static void DrawLine2D(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color, float z);
    static void DrawLine2D(DeviceWin32Dx11& device, const Vector4& a, const Vector4& b, Color color_a,
                           Color color_b, float z);
    static void DrawRect2D(DeviceWin32Dx11& device, const Vector4& rect, Color color, float z);
    static void DrawFillRect2D(DeviceWin32Dx11& device, const Vector4& rect, Color color, float z);
    static void DrawFillRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Color colors[4], float z);
    static void DrawDecalRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Vector4& uv, float z);
    static void DrawDecalRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Vector4& uv, Color color,
                                float z);
    static void DrawDecalRect2D(DeviceWin32Dx11& device, const Vector4& rect, const Vector4& uv,
                                const Color colors[4], float z);

    static void DrawLine(const Vector4& a, const Vector4& b, Color color);
    static void DrawLine(const Vector4& a, const Vector4& b, Color color_a, Color color_b);
    static void DrawTriangle(const Vector4& a, const Vector4& b, const Vector4& c, Color color);
    static void DrawBox(const Vector4& center, float x, float y, float z, Color color);
    static void DrawCube(const Vector4& center, float size, Color color);
    static void DrawRing(const Vector4& center, const Vector4& axis, const Vector4& radius, Color color);
    static void DrawSphere(const Vector4& center, float radius, Color color);
    static void DrawPyramid(const Vector4& base, const Vector4& top, float size, Color color);
    static void DrawCone(const Vector4& base, const Vector4& top, float radius_base, float radius_top, Color color);
    static void DrawAxis(float size);
    static void DrawGrid(unsigned int count, float size, Color color, Color axis_color);
    static void DrawMeshCube(const Vector4& center, float size);
    static void DrawMeshSphere(const Vector4& center, float radius, unsigned int slices);
    static void DrawLine2D(const Vector4& a, const Vector4& b, Color color, float z);
    static void DrawLine2D(const Vector4& a, const Vector4& b, Color color_a, Color color_b, float z);
    static void DrawRect2D(const Vector4& rect, Color color, float z);
    static void DrawFillRect2D(const Vector4& rect, Color color, float z);
    static void DrawFillRect2D(const Vector4& rect, const Color colors[4], float z);
    static void DrawDecalRect2D(const Vector4& rect, const Vector4& uv, float z);
    static void DrawDecalRect2D(const Vector4& rect, const Vector4& uv, Color color, float z);
    static void DrawDecalRect2D(const Vector4& rect, const Vector4& uv, const Color colors[4], float z);

    static ErrorCode CreateTeapot(ShapeData*& shape, float size, unsigned int slices);
    static void ReleaseShape(ShapeData* shape);

private:
    static const unsigned int SEGMENT;  // 32 (defined in DrawUtil.cpp)
    static DeviceWin32Dx11* m_device;
};

}  // namespace GE
}  // namespace XG
