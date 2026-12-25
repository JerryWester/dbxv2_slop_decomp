#pragma once
#include "XG/Api.h"
#include "GE/Resource.h"
#include "XG/ErrorCode.h"
#include "XG/Math.h"
#include "XG/NonCopyable.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11Resource;

namespace XG {
namespace Afx {
struct DisplayDesc;  // Afx/IFramework.h
struct WindowMode;
}
namespace GE {

struct RawSurface;

using XG::Color;
using XG::Vector4;

struct Blend {
    unsigned int value;
};

// Sort key of the commands a device records. GUESS: bitfields (the setters
// use the xor/and/xor merge MSVC emits for them).
union Priority {
    unsigned int value;
    struct {
        unsigned int user : 20;
        unsigned int pass : 4;
        unsigned int buffer : 5;
        unsigned int scene : 3;
    };
};

class XGCORE_API DeviceBase : public NonCopyable<DeviceBase> {
    DeviceBase& operator=(const DeviceBase&) = delete;  // not exported

public:
    DeviceBase();
    // Its vtable folds with DeviceWin32Dx11's (identical contents).
    virtual ~DeviceBase();

    ErrorCode Create();
    void Release();
    void AttachCmdUnit(const CmdUnit* unit);
    void DetachCmdUnit();
    ErrorCode Begin(unsigned int priority);
    ErrorCode End();

    void SetPriority(unsigned int priority);
    void SetPriorityScene(unsigned int scene);
    void SetPriorityBuffer(unsigned int buffer);
    void SetPriorityPass(unsigned int pass);
    void SetPriorityUser(unsigned int user);
    void ApplyPriority();

    void* AllocCommandBuffer(unsigned int size, unsigned int align);
    void* SetUserCommand(unsigned int id, unsigned int size);

    void SetColorSurface(unsigned int index, Surface* surface);
    void SetDepthStencilSurface(Surface* surface);
    void ResetSurface(unsigned int flags);
    void ApplySurface();
    void Clear(unsigned int flags, const Vector4& color, float depth, unsigned int stencil);
    void Clear(unsigned int flags, Color color, float depth, unsigned int stencil);
    void ClearRWTextureUint(Texture2D* texture, const unsigned int values[4]);
    void ClearRWTextureFloat(Texture2D* texture, const float values[4]);
    void ClearRWGenericBufferUint(GenericBuffer* buffer, GenericBufferType type, const unsigned int values[4]);
    void ClearRWGenericBufferFloat(GenericBuffer* buffer, GenericBufferType type, const float values[4]);
    void CopyStructureCount(GenericBuffer* dst, unsigned int offset, GenericBuffer* src);

    void SetViewport(unsigned int x, unsigned int y, unsigned int width, unsigned int height, float min_z,
                     float max_z);
    void SetClipPlane(unsigned int index, const Vector4* plane);
    void SetColorWrite(unsigned int index, unsigned int mask);
    void SetDepthTest(int enable);
    void SetDepthWrite(int enable);
    void SetDepthFunc(unsigned int func);
    void SetAlphaTest(int enable);
    void SetAlphaFunc(unsigned int func, unsigned int ref);
    void SetStencilTest(int enable);
    void SetStencilFunc(unsigned int func, unsigned int ref, unsigned int mask);
    void SetStencilMask(unsigned int mask);
    void SetStencilOp(unsigned int fail, unsigned int zfail, unsigned int pass);
    void SetFillMode(unsigned int mode);
    void SetCullFace(unsigned int mode);
    void SetDepthBias(float bias, float slope_bias);
    void SetBlendState(unsigned int index, Blend blend);
    void SetSampler(ShaderStage stage, unsigned int slot, Sampler* sampler);
    void SetAlphaToCoverage(int enable);
    void SetClipPlaneMode(unsigned int mode);

    void Draw(PrimitiveType type, unsigned int start, unsigned int unused, unsigned int count);
    void DrawInstancedIndirect(PrimitiveType type, GenericBuffer* args, unsigned int offset);
    void DrawIndexed(PrimitiveType type, unsigned int a, unsigned int unused, int base_vertex, unsigned int d, unsigned int e);
    void DrawIndexedInstanced(PrimitiveType type, unsigned int a, unsigned int instances, int base_vertex, unsigned int d, unsigned int e);
    void DrawIndexedInstancedIndirect(PrimitiveType type, GenericBuffer* args, unsigned int offset);
    void DrawDirect(PrimitiveType type, unsigned int count, unsigned int unused, const void* data, unsigned int stride);
    void DrawIndexedDirect(PrimitiveType type, unsigned int count, unsigned int unused, const void* vertices,
                           unsigned int a, unsigned int b, const void* indices);
    void Dispatch(unsigned int x, unsigned int y, unsigned int z);
    void DispatchIndirect(GenericBuffer* args, unsigned int offset);

    void SetVertexBuffer(VertexBuffer* buffer, unsigned int stride, unsigned int offset);
    void SetVertexBuffer(unsigned int slot, VertexBuffer* buffer, unsigned int stride, unsigned int offset);
    void SetIndexBuffer(IndexBuffer* buffer);
    void SetInputLayout(InputLayout* layout);
    void SetVertexShader(VertexShader* shader);
    void SetPixelShader(PixelShader* shader);
    void SetComputeShader(ComputeShader* shader);
    void SetVertexShaderConstantFloat(unsigned int reg, const float* data, unsigned int count);
    void SetVertexShaderConstantBool(unsigned int reg, const int* data, unsigned int count);
    void SetPixelShaderConstantFloat(unsigned int reg, const float* data, unsigned int count);
    void SetPixelShaderConstantBool(unsigned int reg, const int* data, unsigned int count);
    void SetVertexShaderConstantFloatPointer(unsigned int reg, const float* data, unsigned int count);
    void SetPixelShaderConstantFloatPointer(unsigned int reg, const float* data, unsigned int count);
    void SetConstantBuffer(ShaderStage stage, unsigned int slot, ConstantBuffer* buffer);
    void SetConstantBufferRawData(ShaderStage stage, unsigned int slot, const void* data, unsigned int size);
    void SetTexture(unsigned int slot, Texture2D* texture);
    void SetVertexTexture(unsigned int slot, Texture2D* texture);
    void SetTexture(ShaderStage stage, unsigned int slot, Texture2D* texture);
    void SetRWTexture(ShaderStage stage, unsigned int slot, Texture2D* texture);
    void SetGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, GenericBuffer* buffer);
    void SetRWGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, GenericBuffer* buffer,
                            unsigned int initial_count);

    void SetRawColorSurface(unsigned int index, const void* surface);
    void SetRawDepthStencilSurface(const void* surface);
    void SetRawSampler(ShaderStage stage, unsigned int slot, const void* sampler);
    void SetRawVertexBuffer(const void* buffer, unsigned int stride, unsigned int offset);
    void SetRawVertexBuffer(unsigned int slot, const void* buffer, unsigned int stride, unsigned int offset);
    void SetRawIndexBuffer(const void* buffer, unsigned int format);
    void SetRawVertexDeclaration(const void* decl);
    void SetRawVertexShader(const void* shader, const void* layout);
    void SetRawPixelShader(const void* shader, const void* unk);
    void SetRawConstantBuffer(ShaderStage stage, unsigned int slot, const void* buffer);
    void SetRawTexture(unsigned int slot, const void* texture);
    void SetRawVertexTexture(unsigned int slot, const void* texture);
    void SetRawTexture(ShaderStage stage, unsigned int slot, const void* texture);
    void SetRawRWTexture(ShaderStage stage, unsigned int slot, const void* texture);
    void SetRawGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, const void* buffer);
    void SetRawRWGenericBuffer(ShaderStage stage, unsigned int slot, GenericBufferType type, const void* buffer,
                               unsigned int initial_count);

    Priority* m_priority;         // 0x08
    CmdUnit* m_command_list;      // 0x10
};

class XGCORE_API DeviceWin32Dx11 : public DeviceBase {
};

// Function registered with Engine; gets the command payload (after a
// 16-byte header, see DisposableBufferManager).
typedef unsigned int (*UserCommandFunc)(const unsigned __int64* cmd);

// Immediate D3D context the engine hands out (Engine vtable slot 20).
struct EngineContext {
    ID3D11Device* device;          // 0x00
    ID3D11DeviceContext* context;  // 0x08
};

// GUESS: names. What the engine was created with (Engine vtable slot 10).
struct EngineDesc {
    unsigned char unk00[0x20];
    int depth_texture;  // 0x20 1: the main depth buffer can be read as a texture
};

// Slot 6 of the engine; collects the command units of a frame. GUESS: the name.
class ICommandQueue {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;                                  // when the mode is reset
    virtual void vf02(CmdUnit* unit, unsigned int unk) = 0;   // at the start of a frame
    virtual void vf03() = 0;                                  // at the end of a frame
};

class XGCORE_API Engine {
public:
#ifdef XGCORE_EXPORTS
    // LTCG inlined this everywhere inside xgcore (dat_1805f8078).
    static Engine* GetInstance() { return s_instance; }
    static Engine* s_instance;
#else
    static Engine* GetInstance();
#endif

    Engine();
    virtual ~Engine();
    // Slots 1..23 are pure virtual and not named yet.
    virtual void vf01() = 0; virtual void vf02() = 0;
    virtual ErrorCode Reset() = 0;           // [3] GUESS name
    virtual void vf04() = 0;
    virtual void vf05(float elapsed) = 0;    // [5] end of a frame
    virtual ICommandQueue* vf06() = 0;
    virtual void vf07() = 0;
    virtual int NeedsReset() = 0;            // [8] GUESS name
    virtual void vf09() = 0;
    virtual const EngineDesc* GetDesc() = 0;  // [10] GUESS name
    virtual void vf11() = 0;
    virtual const Afx::DisplayDesc* GetDisplayDesc() = 0;           // [12] GUESS name
    virtual void SetDisplayDesc(const Afx::DisplayDesc& desc) = 0;  // [13] GUESS name
    virtual const void* vf14() = 0;  // Returns at least 16 bytes used by RenderSettings.
    virtual int vf15() = 0;  // GUESS: a number, the options of DBXV2 add 1 to it
    virtual void vf16() = 0; virtual void vf17() = 0;
    virtual Afx::WindowMode vf18() = 0;  // GUESS: the mode of the desktop
    virtual void vf19() = 0;
    virtual EngineContext* GetContext() = 0;  // [20] GUESS name
    virtual RawSurface* GetBackBuffer(unsigned int index) = 0;  // [21] GUESS name
    virtual RawSurface* vf22(unsigned int index) = 0;  // GUESS: the depth buffer of a window
    virtual void vf23() = 0;
    virtual unsigned int RegisterUserCommand(UserCommandFunc func) = 0;  // [24] GUESS name
    virtual void UnregisterUserCommand(unsigned int id) = 0;             // [25] GUESS name
    virtual void vf26() = 0; virtual void vf27() = 0; virtual void vf28() = 0;
    virtual void Lock() = 0;                                             // [29] GUESS name
    virtual void Unlock() = 0;                                           // [30] GUESS name
    // GUESS: the GPU time of the last frame; DynamicResolutionMgr compares it
    // with a fraction of the frame time.
    virtual float GetGpuFrameTime() = 0;                                 // [31]
    virtual ErrorCode Initialize(const EngineDesc& desc) = 0;            // [32]
    virtual void Finalize() = 0;                                         // [33]

    unsigned char unk008[0x62c];
    int m_frame_count;  // 0x634 GUESS names: frames in flight and the current one
    int m_frame_index;  // 0x638
};

XGCORE_API void Finalize();

// Holds the engine lock for a scope (the create/release paths of GPU resources).
struct EngineLock {
    EngineLock() { Engine::GetInstance()->Lock(); }
    ~EngineLock() { Engine::GetInstance()->Unlock(); }
};

}  // namespace GE
}  // namespace XG
