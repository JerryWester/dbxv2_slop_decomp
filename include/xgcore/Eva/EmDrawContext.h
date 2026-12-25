#pragma once
#include <string.h>
#include "XG/Api.h"
#include "Eva/EmCamera.h"
#include "GE/Device.h"
#include "GE/Resource.h"
#include "Eva/EmTask.h"
#include "Eva/EmArray.h"

struct ID3D11Device;
struct ID3D11DeviceContext;

namespace XG {
namespace Eva {

enum EmPriorityScene { };
enum EmPriorityPass { };
enum EmPriorityUser { };

enum EmCmpType { };
enum EmStencilOp { };
enum EmCullMode { };
enum EmSystemPrioritySubSceneId { };

enum EmPrimitiveType { };

struct EmViewportRange {
    // Not a POD: render_pass draws with a viewport on the stack and no /GS
    // cookie, which cl adds for a POD struct whose address is taken.
    EmViewportRange() {}
    unsigned int x, y, width, height;
    float min_z, max_z;
};

class EmIndexBuffer;
class EmVertexBuffer;
class EmGenericBuffer;
class EmConstantBuffer;
class EmSampler;
class EmTexture;
class EmCanvas;
class EmObject;

// Pointer ring guarded by a critical section; every instantiation's Push folds
// to sub_1800177d0.
template <class T>
struct EmResQueue {
    void Push(T* item);  // sub_1800177d0
    void Grow(unsigned int capacity);  // sub_180017690

    T** m_data;               // 0x00
    unsigned int m_capacity;  // 0x08
    unsigned int m_count;     // 0x0c
    unsigned int m_head;      // 0x10
    unsigned int m_tail;      // 0x14
    int m_pow2;               // 0x18
    unsigned __int64 m_cs[5];  // 0x20 CRITICAL_SECTION
};

// Resources released by the game wait here until the GPU is done with them.
struct EmResBuffer {
    void ReleaseDirectAll();  // GUESS name, sub_1800179a0
    EmResQueue<EmTexture> m_textures;             // 0x00 (EmTextureContainer::Release)
    EmResQueue<EmSampler> m_samplers;             // 0x48
    EmResQueue<EmVertexBuffer> m_vertex_buffers;  // 0x90
    EmResQueue<EmIndexBuffer> m_index_buffers;    // 0xd8
    EmResQueue<EmConstantBuffer> m_constant_buffers;  // 0x120
    EmResQueue<EmGenericBuffer> m_generic_buffers;  // 0x168
    EmResQueue<EmCanvas> m_canvases;               // 0x1b0
    EmResQueue<EmObject> m_objects;                // 0x1f8
};

// Packed form of EmGeDeviceContext::m_priority (the GE::Priority sort key).
union EmCommandPriority {
    EmCommandPriority() {}
    unsigned int value;
};

class XGCORE_API EmGeDeviceContext {
    // The DLL exports no copy members.
    EmGeDeviceContext(const EmGeDeviceContext&) = delete;
    EmGeDeviceContext& operator=(const EmGeDeviceContext&) = delete;

public:
    EmGeDeviceContext();
    ~EmGeDeviceContext();
    GE::DeviceWin32Dx11* GetGeDevice();
    const GE::DeviceWin32Dx11* GetGeDevice() const;
    const GE::CmdUnit* GetCommandUnit() const;
    EmResBuffer* GetResBuffer();
    void ReleaseDirectAll();
    void* AllocCommandBuffer(unsigned int size, unsigned int align);
    void ResetContextStateCommand();

    void GetZBufferState(int& enable, int& write) const;
    void SetZBufferState(int enable, int write);
    void SetZTestFunc(EmCmpType func);
    void SetStencilBufferState(int enable);
    void SetStencilTestFunc(int ref, EmCmpType func, unsigned int read_mask, unsigned int write_mask);
    void SetStencilOperation(EmStencilOp fail, EmStencilOp zfail, EmStencilOp pass);
    void SetColorBufferMask(unsigned int mask);
    void SetColorBufferMaskMrt(unsigned int mask, unsigned int index);
    void SetCullMode(EmCullMode mode);
    void GetZTestFunc(EmCmpType& func) const;
    void ApplyZTestFunc();
    void GetStencilBufferState(int& enable) const;
    void GetStencilTestFunc(int& ref, EmCmpType& func, unsigned int& read_mask, unsigned int& write_mask) const;
    void GetStencilOperation(EmStencilOp& fail, EmStencilOp& zfail, EmStencilOp& pass) const;
    void GetBlendState(unsigned int index, GE::Blend& blend) const;
    void GetAlphaTestState(int& enable) const;
    void GetAlphaTestFunc(EmCmpType& func, int& ref) const;
    void SetAlphaTestState(int enable);
    void SetAlphaTestFunc(EmCmpType func, int ref);
    void ApplyAlphaTestState();
    void SetAlphaToCoverage(int enable);
    void GetColorBufferMask(unsigned int& mask) const;
    void GetColorBufferMaskMrt(unsigned int& mask, unsigned int index) const;
    void GetCullMode(EmCullMode& mode) const;
    void ApplyCullMode();
    void GetViewport(EmViewportRange& range) const;
    void SetClipPlaneFlag(unsigned int flag);
    void SetVertexDeclaration(const void* decl);
    void SetDepthStencil(const void* depth_stencil);
    void ApplyRenderTarget();
    void ResetRenderTarget();
    int IsMRT() const;
    void ClearBuffer(unsigned int flags, unsigned int color, float depth, unsigned int stencil);

    void SetVertexShaderConstantF(unsigned int reg, const float* data, unsigned int count);
    void SetVertexShaderConstantB(unsigned int reg, const int* data, unsigned int count);
    void SetPixelShaderConstantF(unsigned int reg, const float* data, unsigned int count);
    void SetPixelShaderConstantB(unsigned int reg, const int* data, unsigned int count);

    void PushPriority();
    void PopPriority();
    void ApplyPriority();
    void SetPriorityScene(EmPriorityScene scene);
    EmPriorityScene GetPriorityScene() const;
    void SetPrioritySubScene(unsigned int sub);
    unsigned int GetPrioritySubScene() const;
    void SetPriorityPass(EmPriorityPass pass);
    EmPriorityPass GetPriorityPass() const;
    void SetPriorityUser(unsigned int user);
    unsigned int GetPriorityUser() const;
    void ApplyPrioritySet(EmPriorityScene scene, unsigned int sub, EmPriorityPass pass, EmPriorityUser user);
    void ApplyPrioritySubScene(unsigned int sub);
    void SetSystemPrioritySubScene(EmSystemPrioritySubSceneId id, unsigned int sub);
    unsigned int GetSystemPrioritySubScene(EmSystemPrioritySubSceneId id) const;
    void PushCommandPriority(EmCommandPriority priority);
    EmCommandPriority PopCommandPriority();

    void ApplyZBufferState();
    void ApplyStencilBufferState();
    void ApplyStencilTestFunc();
    void ApplyStencilOperation();
    void SetBlendState(unsigned int index, GE::Blend blend);
    void ApplyBlendState(unsigned int index);
    void ApplyAlphaTestFunc();
    void ApplyColorBufferMaskMrt(unsigned int index);
    void SetViewport(const EmViewportRange& range);
    void SetClipPlane(unsigned int index, const EmVector& plane);
    void SetDepthBias(float bias, float slope_bias);
    void SetInputLayout(GE::InputLayout* layout);
    void SetVertexShader(const void* shader);
    void SetPixelShader(const void* shader);
    void SetTexture(unsigned int slot, const void* texture);
    void SetVertexTexture(unsigned int slot, const void* texture);
    void SetRenderTarget(unsigned int index, const void* target);
    void SetVertexShaderConstantDirectF(unsigned int reg, const float* data, unsigned int count);
    void SetPixelShaderConstantDirectF(unsigned int reg, const float* data, unsigned int count);
    void SetPriority(EmCommandPriority priority);
    EmCommandPriority GetPriority() const;
    void SavePriority();
    void LoadPriority();
    void SetPriorityUserDepth(float depth, float near_z, float far_z);
    void ResetContextState(unsigned int width, unsigned int height);
    void CopyContext(const EmGeDeviceContext& src);
    void Create();
    void Release();
    void BeginCommandBuffer();
    void EndCommandBuffer();
    void SetAlphaBlendPriority(EmPriorityScene scene, unsigned int sub);
    void SetLowRezAlphaBlendPriority(EmPriorityScene scene, unsigned int sub);
    void DrawPrimitive(EmPrimitiveType type, unsigned int start, unsigned int count);
    void DrawPrimitiveDirect(EmPrimitiveType type, unsigned int count, const void* data, unsigned int stride);
    void DrawPrimitiveUP(EmPrimitiveType type, unsigned int count, const void* data, unsigned int stride);
    void DrawIndexedPrimitive(EmPrimitiveType type, unsigned int a, unsigned int b, unsigned int base_vertex,
                              unsigned int d);
    void DrawIndexedInstancedPrimitive(EmPrimitiveType type, unsigned int a, unsigned int b, unsigned int instances,
                                       unsigned int base_vertex, unsigned int e);
    void DrawIndexedPrimitiveDirect(EmPrimitiveType type, unsigned int vertex_count, unsigned int count,
                                    const unsigned short* indices, const void* vertices, unsigned int stride);
    void DrawIndexedPrimitiveUP(EmPrimitiveType type, unsigned int vertex_count, unsigned int count,
                                const unsigned short* indices, const void* vertices, unsigned int stride);
    void DrawInstancedIndirectPrimitive(EmPrimitiveType type, GE::GenericBuffer* args, unsigned int offset);
    void DrawIndexedInstancedIndirectPrimitive(EmPrimitiveType type, GE::GenericBuffer* args, unsigned int offset);
    void SetVertexBuffer(GE::VertexBuffer* buffer, unsigned int slot, unsigned int stride, unsigned int offset);
    void SetIndexBuffer(GE::IndexBuffer* buffer);

    int m_zbuffer_enable;                  // 0x000
    int m_zwrite_enable;                   // 0x004
    unsigned int m_ztest_func;             // 0x008
    int m_stencil_enable;                  // 0x00c
    unsigned int m_stencil_func;           // 0x010
    int m_stencil_ref;                     // 0x014
    unsigned int m_stencil_read_mask;      // 0x018
    unsigned int m_stencil_write_mask;     // 0x01c
    unsigned int m_stencil_fail;           // 0x020
    unsigned int m_stencil_zfail;          // 0x024
    unsigned int m_stencil_pass;           // 0x028
    GE::Blend m_blend[8];                  // 0x02c
    int m_alpha_test_enable;               // 0x04c
    unsigned int m_alpha_test_func;        // 0x050
    int m_alpha_test_ref;                  // 0x054
    unsigned int m_color_mask[8];          // 0x058
    unsigned int m_cull_mode;              // 0x078
    EmViewportRange m_viewport;            // 0x07c
    const void* m_render_target[8];        // 0x098
    unsigned int m_priority[4];            // 0x0d8  scene, sub scene, pass, user
    unsigned int m_saved_priority[4];      // 0x0e8  SavePriority/LoadPriority
    EmCommandPriority m_command_priority[32];  // 0x0f8
    unsigned int m_command_priority_depth;     // 0x178
    unsigned int m_system_sub_scene[15];       // 0x17c
    EmResBuffer m_res_buffer;              // 0x1b8
    unsigned char m_cmd_unit[0x10];        // 0x3f8  GE::CmdUnit
    GE::DeviceWin32Dx11 m_device;          // 0x408
};


#ifdef XGCORE_EXPORTS
// Internal callers inline this packet; clients call the exported entry point.
inline void EmGeDeviceContext::DrawPrimitiveDirect(EmPrimitiveType type, unsigned int count, const void* data,
                                            unsigned int stride) {
    unsigned long long* cmd = m_device.m_command_list->Allocate(6, 8);
    cmd[0] = (0x24ULL << 16) | 6;
    cmd[1] = type;
    cmd[2] = count;
    cmd[3] = 0;
    cmd[4] = stride;
    cmd[5] = reinterpret_cast<unsigned long long>(data);
}

// Copies the state in front of the resource buffer. The game has it on its own
// at 0x180019600 and expands it in EmDrawContext::CopyContext at 0x18001ad20.
inline void EmGeDeviceContext::CopyContext(const EmGeDeviceContext& src) {
    memcpy(this, &src, 0x1b8);
}

inline unsigned int packPriority(const unsigned int* priority) {
    return ((((priority[0] << 6) | (priority[1] & 0x3f)) << 4 | (priority[2] & 0xf)) << 20) |
           (priority[3] & 0xfffff);
}

inline void unpackPriority(unsigned int* priority, unsigned int value) {
    priority[0] = value >> 30;
    priority[1] = (value >> 24) & 0x3f;
    priority[2] = (value >> 20) & 0xf;
    priority[3] = value & 0xfffff;
}

// The stack of command priorities. The game has the three members on their own at
// 0x180019720, 0x180019770 and 0x180019230 and expands them in
// BoundingVolume::Draw at 0x1800a8830; the first also in EmSpriteWork::DebugBegin
// at 0x18007e800.
inline void EmGeDeviceContext::PushPriority() {
    if (m_command_priority_depth < 31) {
        m_command_priority[m_command_priority_depth].value = packPriority(m_priority);
        ++m_command_priority_depth;
    }
}

inline void EmGeDeviceContext::PopPriority() {
    unsigned int value;
    if (m_command_priority_depth == 0) {
        value = m_command_priority[0].value;
    } else {
        --m_command_priority_depth;
        value = m_command_priority[m_command_priority_depth].value;
    }
    m_device.m_priority->value = value;
    unpackPriority(m_priority, value);
}

inline void EmGeDeviceContext::SetPriorityPass(EmPriorityPass pass) { m_priority[2] = pass; }

#endif



}  // namespace Eva
}  // namespace XG

#include "Eva/EmShaderContext.h"

namespace XG {
namespace Eva {

// The per-context draw settings (sub_180018010 constructs them).
struct EmDrawContextState {
    EmDrawContextState() throw();

    unsigned int m_flags;                       // 0x00
    EmTextureContainer* m_texture_container;    // 0x08
    EmMaterialContainer* m_material_container;  // 0x10
    unsigned int m_shadow_map_canvas;           // 0x18
    unsigned int m_shadow_map_slot;             // 0x1c
    EmFrustum m_culling_frustum;                // 0x20
    EmMatrix m_culling_matrix;                  // 0x50
    int m_common_material_index;                // 0x90
    unsigned int m_material_animation_channel;  // 0x94
    unsigned char m_unk98[8];
};

class XGCORE_API EmDrawContext {
    // The DLL exports no copy members.
    EmDrawContext(const EmDrawContext&) = delete;
    EmDrawContext& operator=(const EmDrawContext&) = delete;

public:
    // Flags in m_flags.
    enum {
        FLAG_TEXTURE = 0x1,
        FLAG_MATERIAL = 0x2,
        FLAG_BLEND_SORT = 0x4,
        FLAG_FRUSTUM_CULLING = 0x8,
        FLAG_BLEND_ONLY_SUB_SCENE = 0x10,
        FLAG_PREV_PALETTE_MATRIX = 0x20,
        FLAG_STENCIL_OBJECT_MODE = 0x40,
        FLAG_SUB_SCENE_CHANGE = 0x80,
        FLAG_ACAA_MODE = 0x100,
        FLAG_SHADOW_MAP_TEXTURE = 0x200,
    };

    EmDrawContext() throw();
    ~EmDrawContext();
    void Create(unsigned int id);
    void Release();

    EmShaderContext* GetShaderContext();
    const EmShaderContext* GetShaderContext() const;
    EmGeDeviceContext* GetGeDeviceContext();
    const EmGeDeviceContext* GetGeDeviceContext() const;
    EmGeDeviceContext* GetGDC();
    GE::DeviceWin32Dx11* GetGeDevice();
    const GE::DeviceWin32Dx11* GetGeDevice() const;
    const GE::CmdUnit* GetCommandUnit() const;
    unsigned int GetContextId() const;
    void SetD3DDevice(ID3D11Device* device, ID3D11DeviceContext* device_context);
    void ResetContext(unsigned int a, unsigned int b);

    void SetCommonMaterial(int index);
    void SetCommonMaterial(const char* name);
    void CopyContext(const EmDrawContext& src);
    int GetCommonMaterialIndex();
    void ApplyCommonMaterial(unsigned int flags);
    void ApplyShadowMapTexture();

    EmTextureContainer* GetTextureContainer();
    void SetTextureContainer(EmTextureContainer* container);
    EmMaterialContainer* GetMaterialContainer();
    void SetMaterialContainer(EmMaterialContainer* container);
    unsigned int GetMaterialAnimationChannelFlag() const;
    void SetMaterialAnimationChannelFlag(unsigned int flag);

    unsigned int GetDrawContextFlag() const;
    void SetDrawContextFlag(unsigned int flag);
    void SetDrawContextFlagOn(unsigned int flag);
    void SetDrawContextFlagOff(unsigned int flag);
    int IsDrawContextFlag(unsigned int flag) const;

    int GetTextureEnable() const;
    void SetTextureEnable(int enable);
    int GetMaterialEnable() const;
    void SetMaterialEnable(int enable);
    int GetBlendSortEnable() const;
    void SetBlendSortEnable(int enable);
    int GetFrustumCullingEnable(EmFrustum* frustum, EmMatrix* matrix) const;
    void SetFrustumCullingEnable(int enable, const EmFrustum* frustum, const EmMatrix* matrix);
    int GetBlendOnlySubSceneEnable() const;
    void SetBlendOnlySubSceneEnable(int enable);
    int GetPrevPaletteMatrixEnable() const;
    void SetPrevPaletteMatrixEnable(int enable);
    int GetStencilObjectModeEnable() const;
    void SetStencilObjectModeEnable(int enable);
    int GetSubSceneChangeEnable() const;
    void SetSubSceneChangeEnable(int enable);
    int GetAcaaModeEnable() const;
    void SetAcaaModeEnable(int enable);
    int GetShadowMapTextureEnable() const;
    void SetShadowMapTextureEnable(int enable, unsigned int slot, unsigned int canvas);

    ID3D11Device* m_device;                       // 0x000
    ID3D11DeviceContext* m_device_context;        // 0x008
    EmShaderContext m_shader_context;             // 0x010
    EmGeDeviceContext m_ge_device_context;        // 0x810
    EmDrawContextState m_state;                   // 0xc30  copied whole by CopyContext
    unsigned int m_context_id;                    // 0xcd0
};

}  // namespace Eva
}  // namespace XG

namespace XG {
namespace Eva {

// Settings for EmDraw::Initialize: context count and the shift (log2 capacity)
// of every resource pool.
struct EmDrawDesc {
    unsigned int flags;                    // 0x00  copied to EmDraw::m_flags
    unsigned int context_num;              // 0x04
    unsigned int canvas_shift;             // 0x08
    unsigned int texture_shift;            // 0x0c
    unsigned int sampler_shift;            // 0x10
    unsigned int vertex_buffer_shift;      // 0x14
    unsigned int index_buffer_shift;       // 0x18
    unsigned int constant_buffer_shift;    // 0x1c
    unsigned int generic_buffer_shift;     // 0x20
    unsigned int shader_driver_shift;      // 0x24
    unsigned int global_driver_shift;      // 0x28
    unsigned int material_container_num;   // 0x2c
};

// Memory use and pool fill of every resource kind (EmDraw::GetResourceInfo).
struct EmDrawResInfo {
    unsigned int canvas_bytes;            // 0x00
    unsigned int texture_bytes;           // 0x04
    unsigned int unk08;                   // 0x08  always 0
    unsigned int vertex_buffer_bytes;     // 0x0c
    unsigned int index_buffer_bytes;      // 0x10
    unsigned int constant_buffer_bytes;   // 0x14
    unsigned int generic_buffer_bytes;    // 0x18
    unsigned int canvas_num;              // 0x1c
    unsigned int texture_num;             // 0x20
    unsigned int sampler_num;             // 0x24
    unsigned int vertex_buffer_num;       // 0x28
    unsigned int index_buffer_num;        // 0x2c
    unsigned int constant_buffer_num;     // 0x30
    unsigned int generic_buffer_num;      // 0x34
    unsigned int canvas_max;              // 0x38
    unsigned int texture_max;             // 0x3c
    unsigned int sampler_max;             // 0x40
    unsigned int vertex_buffer_max;       // 0x44
    unsigned int index_buffer_max;        // 0x48
    unsigned int constant_buffer_max;     // 0x4c
    unsigned int generic_buffer_max;      // 0x50
};

XGCORE_API float emConvertToPlatformMipMapBias(float bias);

// The draw contexts EmDraw owns (one heap block, new[]-constructed).
struct EmDrawContextArray {
    EmDrawContextArray(unsigned int count);
    ~EmDrawContextArray() { delete[] m_data; }

    EmDrawContext* m_data;  // 0x00
    unsigned int m_count;   // 0x08
};

class XGCORE_API EmDraw {
public:
    EmDraw();
    virtual void Uninstantiate() {}
    virtual ~EmDraw();

    static EmDraw* GetInstance();
    static EmDraw* Instantiate(const char* file, int line, const char* name);

    void Initialize(const EmDrawDesc& desc);
    void Finalize();
    int IsInitialized() const;
    unsigned int IsOptimizeMatrixPalette() const;
    void CleanupResources();
    void ResetDevice();
    void LostDevice();
    GE::CmdUnit* GetLastCommandUnit();
    void GetResourceInfo(EmDrawResInfo& info) const;
    EmDrawContext* GetContext(unsigned int index);
    unsigned int GetContextNum() const;
    void SetD3DDevice(ID3D11Device* device, ID3D11DeviceContext* device_context);
    void SetFullScreenSize(unsigned int width, unsigned int height);
    void SetDeviceEventProc(void (*lost_cb)(), void (*reset_cb)(unsigned int), unsigned int arg);
    const EmDrawContext* GetContext(unsigned int index) const;
    const EmShaderContext* GetShaderContext(unsigned int index) const;
    const EmGeDeviceContext* GetGeDeviceContext(unsigned int index) const;
#ifndef XGCORE_EXPORTS
    EmGeDeviceContext* GetGeDeviceContext(unsigned int index);
    EmShaderContext* GetShaderContext(unsigned int index);
#endif
    void GetFullScreenSize(unsigned int& width, unsigned int& height) const;

    EmDrawContextArray* contextArray() const { return reinterpret_cast<EmDrawContextArray*>(m_contexts); }

    ID3D11Device* m_device;                           // 0x08
    ID3D11DeviceContext* m_device_context;            // 0x10
    EmDrawContext** m_contexts;  // 0x18  really an EmDrawContextArray*: [0] is the first context
    unsigned int m_width;        // 0x20  full screen size
    unsigned int m_height;       // 0x24
    unsigned int m_reset_count;  // 0x28
    unsigned int m_lost_count;   // 0x2c
    unsigned int m_flags;        // 0x30  2: defer object releases to the GPU fence
    void (*m_lost_device_callback)();                 // 0x38
    void (*m_reset_device_callback)(unsigned int);    // 0x40
    unsigned int m_reset_device_arg;                  // 0x48
};


class EmTechnique;

class EmShaderDriverFlagSet;
enum EmResult : int;

// Techniques are named "name VS	PS	/params"; entries from m_user_start on were added by the game.
class XGCORE_API EmTechniqueContainer {
public:
    EmTechniqueContainer();
    virtual void vf00();                 // [0] empty
    virtual ~EmTechniqueContainer();     // [1]
    virtual void Uninstantiate();        // [2]

    static EmTechniqueContainer* GetInstance();
    static EmTechniqueContainer* Instantiate(const char* file, int line, const char* name);

    void Initialize();
    void Finalize();
    EmResult CreateAddTechnique(const char* setting);
    EmResult CreateAdd(const void* data, unsigned int size, int user);
    EmResult Create(const void* data, unsigned int size, int user);
    void CreateDefaultTechnique();
    void Release();
    void ReleaseUser();
    EmResult GetTechniqueData(int& index, EmShaderDriverFlagSet& flags, const char* name) const;
    int GetIndex(const char* name) const;
    int GetSize() const;  // from the import of DBXV2
#ifndef XGCORE_EXPORTS
    int GetDefaultTechniqueIndex() const;  // DBXV2 imports it
#endif
    const char* GetName(int index) const;
    void GetShaderIndex(int& vs, int& ps, int index) const;
    void ApplyTechnique(EmDrawContext* context, int index);
    void ApplyVertexShader(EmDrawContext* context, int index);
    void ApplyPixelShader(EmDrawContext* context, int index);

protected:
    // Parses "name vs ps [/MtxP ids] [/GblP ids] [/VsP ids] [/PsP ids]".
    EmResult analyseSettingString(char* name, int& vs, int& ps, EmShaderDriverFlagSet& flags, const char* setting);

public:
    EmPtrArray<EmTechnique> m_techniques;  // 0x08
    int m_unk18;
    unsigned int m_user_start;             // 0x1c
};

}  // namespace Eva
}  // namespace XG

#include "Eva/EmCanvas.h"

