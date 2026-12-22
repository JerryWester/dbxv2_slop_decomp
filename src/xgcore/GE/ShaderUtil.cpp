#include "GE/ShaderUtil.h"

#include <string.h>

namespace XG {
namespace GE {

namespace {

// GUESS: command ids. 0x2e and 0x2f are vertex shader float constants (two
// banks), 0x33 pixel shader float constants.
enum {
    CMD_INPUT_LAYOUT = 0x2a,
    CMD_VERTEX_SHADER = 0x2b,
    CMD_PIXEL_SHADER = 0x2c,
    CMD_VS_CONSTANT = 0x2e,
    CMD_VS_CONSTANT_EX = 0x2f,
    CMD_PS_CONSTANT = 0x33,
};

// Inlined copies of the device setters (LTCG inlined them across units).
inline void setResource(DeviceWin32Dx11& device, unsigned int id, Resource* resource) {
    if (!resource) return;
    resource->AddRef();
    unsigned long long* cmd = device.m_command_list->Allocate(2, 8);
    cmd[0] = (id << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(resource);
}

// Payloads are copied as plain floats (the command buffer is only 8-byte
// aligned).
struct Float16 {
    float v[16];
};

// DeviceBase::Set*ShaderConstantFloat with a constant count. The payload size
// has to come from count, as in the setters: a fixed-size copy is stored before
// the command header when the vector is already in a register.
inline void setVector(DeviceWin32Dx11& device, unsigned int id, unsigned long long arg, const Vector4& v,
                      unsigned int count = 1) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned long long* cmd = device.m_command_list->Allocate(((size + 7) >> 3) + 4, 16);
    cmd[0] = (id << 16) | 6;
    cmd[1] = arg;
    memcpy(cmd + 4, &v, size);
}

inline void setMatrix(DeviceWin32Dx11& device, unsigned long long arg, const Matrix4& m) {
    unsigned long long* cmd = device.m_command_list->Allocate(12, 16);
    cmd[0] = (CMD_VS_CONSTANT << 16) | 12;
    cmd[1] = arg;
    *reinterpret_cast<Float16*>(cmd + 4) = reinterpret_cast<const Float16&>(m);
}

}  // namespace

void ShaderUtil::Create(ShaderResource* resource) { m_resource = resource; }

void ShaderUtil::Release() {
    if (m_resource) {
        delete m_resource;
        m_resource = 0;
    }
}

ShaderResource* ShaderUtil::GetResource() { return m_resource; }

void ShaderUtil::SetShader(DeviceWin32Dx11& device, int shader) {
    setResource(device, CMD_INPUT_LAYOUT, m_resource->GetInputLayout());
    setResource(device, CMD_VERTEX_SHADER, m_resource->GetVertexShader(shader));
    setResource(device, CMD_PIXEL_SHADER, m_resource->GetPixelShader(shader));
}

// Orthographic projection from pixels to clip space, y down. The odd store
// order is what reproduces the original instruction order (and store pairing).
void ShaderUtil::SetScreen(Matrix4& out, unsigned int width, unsigned int height) {
    float w = static_cast<float>(width);
    float h = static_cast<float>(height);
    if (w == 0.0f) w = 1.0f;
    if (h == 0.0f) h = 1.0f;
    out.m[3][3] = 1.0f;
    out.m[2][2] = 1.0f;
    out.m[2][3] = 0.0f;
    out.m[3][1] = 0.0f;
    out.m[3][2] = 0.0f;
    out.m[3][0] = 0.0f;
    out.m[2][0] = 0.0f;
    out.m[2][1] = 0.0f;
    out.m[1][2] = 0.0f;
    out.m[1][0] = 0.0f;
    out.m[0][1] = 0.0f;
    out.m[0][2] = 0.0f;
    out.m[0][0] = 1.0f / w * 2.0f;
    out.m[0][3] = -1.0f;
    out.m[1][3] = 1.0f;
    out.m[1][1] = -2.0f / h;
}

void ShaderUtil::ApplyMatrix2D(DeviceWin32Dx11& device, const Matrix4& matrix) { setMatrix(device, 4, matrix); }
void ShaderUtil::ApplyWorldMatrix(DeviceWin32Dx11& device, const Matrix4& matrix) { setMatrix(device, 0x40004, matrix); }
void ShaderUtil::ApplyLightDirection(DeviceWin32Dx11& device, const Vector4& dir) {
    setVector(device, CMD_VS_CONSTANT_EX, 8, dir);
}
void ShaderUtil::ApplyCubeFace(DeviceWin32Dx11& device, int face) {
    Vector4 v;
    v.x = static_cast<float>(face);
    setVector(device, CMD_VS_CONSTANT_EX, 9, v);
}
void ShaderUtil::ApplyGammaBias(DeviceWin32Dx11& device, const Vector4& gamma) {
    setVector(device, CMD_PS_CONSTANT, 0, gamma);
}
void ShaderUtil::ApplyGammaBias(DeviceWin32Dx11& device, float gamma) {
    __m128 value = _mm_set_ps(1.0f, gamma, gamma, gamma);
    setVector(device, CMD_PS_CONSTANT, 0, reinterpret_cast<const Vector4&>(value));
}
void ShaderUtil::ApplyMaterialDiffuse(DeviceWin32Dx11& device, const Vector4& color) {
    setVector(device, CMD_PS_CONSTANT, 1, color);
}
void ShaderUtil::ApplyMaterialAmbient(DeviceWin32Dx11& device, const Vector4& color) {
    setVector(device, CMD_PS_CONSTANT, 2, color);
}
void ShaderUtil::ApplyLightDiffuse(DeviceWin32Dx11& device, const Vector4& color) {
    setVector(device, CMD_PS_CONSTANT, 3, color);
}
void ShaderUtil::ApplyLightAmbient(DeviceWin32Dx11& device, const Vector4& color) {
    setVector(device, CMD_PS_CONSTANT, 4, color);
}
void ShaderUtil::ApplyMaskColor(DeviceWin32Dx11& device, const Vector4& color) {
    setVector(device, CMD_PS_CONSTANT, 5, color);
}

void ShaderUtil::SetGeDevice(DeviceWin32Dx11* device) { m_device = device; }
void ShaderUtil::SetScreen(unsigned int width, unsigned int height) { SetScreen(m_wvp2d, width, height); }
void ShaderUtil::SetShader(int shader) { SetShader(*m_device, shader); }
void ShaderUtil::ApplyMatrix(const Matrix4& matrix) { ApplyMatrix2D(*m_device, matrix); }
void ShaderUtil::ApplyMatrix2D() { ApplyMatrix2D(*m_device, m_wvp2d); }
void ShaderUtil::ApplyWorldMatrix(const Matrix4& matrix) { ApplyWorldMatrix(*m_device, matrix); }
void ShaderUtil::ApplyLightDirection(const Vector4& dir) { ApplyLightDirection(*m_device, dir); }
void ShaderUtil::ApplyCubeFace(int face) { ApplyCubeFace(*m_device, face); }
void ShaderUtil::ApplyGammaBias(const Vector4& gamma) { ApplyGammaBias(*m_device, gamma); }
void ShaderUtil::ApplyGammaBias(float gamma) { ApplyGammaBias(*m_device, gamma); }
void ShaderUtil::ApplyMaterialAmbient(const Vector4& color) { ApplyMaterialAmbient(*m_device, color); }
void ShaderUtil::ApplyMaterialDiffuse(const Vector4& color) { ApplyMaterialDiffuse(*m_device, color); }
void ShaderUtil::ApplyLightAmbient(const Vector4& color) { ApplyLightAmbient(*m_device, color); }
void ShaderUtil::ApplyLightDiffuse(const Vector4& color) { ApplyLightDiffuse(*m_device, color); }
void ShaderUtil::ApplyMaskColor(const Vector4& color) { ApplyMaskColor(*m_device, color); }

}  // namespace GE
}  // namespace XG
