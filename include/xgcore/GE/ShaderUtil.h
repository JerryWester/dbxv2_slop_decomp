#pragma once
#include "XG/Api.h"
#include "XG/Math.h"
#include "GE/Device.h"

namespace XG {
namespace GE {

// Shaders used by the debug drawing in DrawUtil. GUESS: method names from the
// order DrawUtil::SetShader uses them (input layout, vertex, pixel).
class ShaderResource {
public:
    virtual ~ShaderResource();
    virtual InputLayout* GetInputLayout() = 0;      // [1]
    virtual VertexShader* GetVertexShader(int) = 0;  // [2]
    virtual PixelShader* GetPixelShader(int) = 0;    // [3]
};

// Shader state for the debug drawing. Every Apply* has a form that takes the
// device and one that uses the device set with SetGeDevice (which, unlike
// DrawUtil, it does not check for null).
class XGCORE_API ShaderUtil {
public:
    static void Create(ShaderResource* resource);
    static void Release();
    static ShaderResource* GetResource();

    static void SetShader(DeviceWin32Dx11& device, int shader);
    static void SetScreen(Matrix4& out, unsigned int width, unsigned int height);
    static void ApplyMatrix2D(DeviceWin32Dx11& device, const Matrix4& matrix);
    static void ApplyWorldMatrix(DeviceWin32Dx11& device, const Matrix4& matrix);
    static void ApplyLightDirection(DeviceWin32Dx11& device, const Vector4& dir);
    static void ApplyCubeFace(DeviceWin32Dx11& device, int face);
    static void ApplyGammaBias(DeviceWin32Dx11& device, const Vector4& gamma);
    static void ApplyGammaBias(DeviceWin32Dx11& device, float gamma);
    static void ApplyMaterialAmbient(DeviceWin32Dx11& device, const Vector4& color);
    static void ApplyMaterialDiffuse(DeviceWin32Dx11& device, const Vector4& color);
    static void ApplyLightAmbient(DeviceWin32Dx11& device, const Vector4& color);
    static void ApplyLightDiffuse(DeviceWin32Dx11& device, const Vector4& color);
    static void ApplyMaskColor(DeviceWin32Dx11& device, const Vector4& color);

    static void SetGeDevice(DeviceWin32Dx11* device);
    static void SetScreen(unsigned int width, unsigned int height);
    static void SetShader(int shader);
    static void ApplyMatrix(const Matrix4& matrix);
    static void ApplyMatrix2D();
    static void ApplyWorldMatrix(const Matrix4& matrix);
    static void ApplyLightDirection(const Vector4& dir);
    static void ApplyCubeFace(int face);
    static void ApplyGammaBias(const Vector4& gamma);
    static void ApplyGammaBias(float gamma);
    static void ApplyMaterialAmbient(const Vector4& color);
    static void ApplyMaterialDiffuse(const Vector4& color);
    static void ApplyLightAmbient(const Vector4& color);
    static void ApplyLightDiffuse(const Vector4& color);
    static void ApplyMaskColor(const Vector4& color);

private:
    static DeviceWin32Dx11* m_device;
    static ShaderResource* m_resource;
    static Matrix4 m_wvp2d;
};

}  // namespace GE
}  // namespace XG
