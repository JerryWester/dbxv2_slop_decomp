#pragma once
// The D3D11 side of the engine, for xgcore only: the state that the recorded
// commands of a device (GE/Device) set, and the functions which carry them out.
// GUESS: every name here. The addresses at 0x18033fd30 are a table of these
// functions; its index is the command id minus 4.
#ifndef XG_GE_CMDUNIT_EXPORT_NAMES
#define XG_GE_CMDUNIT_EXPORT_NAMES
#endif
#include "GE/CaptureUtil.h"
#include "GE/EngineImpl.h"
#include "GE/StaticCmdUnit.h"
#include <d3d11.h>
#include <intrin.h>
#include <string.h>
#include <bitset>
#include <utility>
#include <vector>

namespace XG {
namespace GE {

// What Surface::GetResource and Engine::GetBackBuffer return.
struct SurfaceViews {
    ID3D11RenderTargetView* target;  // 0x00
    ID3D11DepthStencilView* depth;   // 0x08
};

// What GenericBuffer::GetPlatformResource returns. A pair of views for each
// GenericBufferType.
struct GenericBufferViews {
    ID3D11Buffer* buffer;  // 0x00
    struct {
        ID3D11ShaderResourceView* resource;  // 0x00
        ID3D11UnorderedAccessView* access;   // 0x08
    } views[3];                              // 0x08
};

enum {
    STAGE_VERTEX_DX11,
    STAGE_HULL_DX11,
    STAGE_DOMAIN_DX11,
    STAGE_GEOMETRY_DX11,
    STAGE_PIXEL_DX11,
    STAGE_COMPUTE_DX11,
    STAGE_COUNT,
    STAGES_DRAW = 0x1f,
    STAGES_COMPUTE = 0x20,
};
enum { SAMPLER_COUNT = 16, VERTEX_BUFFER_COUNT = 16, COLOR_SURFACE_COUNT = 8 };
enum { RESOURCE_COUNT = 128, ACCESS_COUNT = 8, CONSTANT_BUFFER_COUNT = 14 };

// Loose constants exist for the vertex and the pixel shader only.
enum { CONSTANTS_VERTEX, CONSTANTS_PIXEL, CONSTANTS_COUNT };
enum { CONSTANT_COUNT = 256, CONSTANT_BLOCK_COUNT = 8, BOOL_CONSTANT_COUNT = 16 };

struct __declspec(align(16)) ShaderConstant {
    ShaderConstant() {}
    ShaderConstant& operator=(const ShaderConstant& other) {
        _mm_store_ps(value, _mm_load_ps(other.value));
        return *this;
    }

    float value[4];
};

struct DepthStateDX11 {
    DepthStateDX11() : test(1), write(1), func(4) {}

    unsigned int test;   // 0x00
    unsigned int write;  // 0x04
    unsigned int func;   // 0x08
};

struct StencilStateDX11 {
    StencilStateDX11() : test(0), func(8), func_mask(0xffffffff), mask(0xffffffff), fail(1), zfail(1), pass(1) {}

    unsigned int test;       // 0x00
    unsigned int func;       // 0x04
    unsigned int ref;        // 0x08
    unsigned int func_mask;  // 0x0c
    unsigned int mask;       // 0x10
    unsigned int fail;       // 0x14
    unsigned int zfail;      // 0x18
    unsigned int pass;       // 0x1c
};

// One value of DeviceBase::SetBlendState.
union BlendValueDX11 {
    BlendValueDX11() : value(0x01220122) {}

    unsigned int value;
    struct {
        unsigned int src : 5;
        unsigned int op : 3;
        unsigned int dst : 8;
        unsigned int src_alpha : 5;
        unsigned int op_alpha : 3;
        unsigned int dst_alpha : 8;
    };
};

struct BlendStateDX11 {
    BlendStateDX11() : alpha_to_coverage(0) {}

    BlendValueDX11 blend[COLOR_SURFACE_COUNT];      // 0x00
    unsigned int color_write[COLOR_SURFACE_COUNT];  // 0x20
    unsigned int alpha_to_coverage;                 // 0x40
};

struct AlphaStateDX11 {
    AlphaStateDX11() : test(0), func(8), ref(0xff) {}

    unsigned int test;  // 0x00
    unsigned int func;  // 0x04
    unsigned int ref;   // 0x08
};

struct OutputStateDX11 {
    OutputStateDX11() {
        for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
            blending.blend[i].value = 0x01220122;
            blending.color_write[i] = 0xf;
        }
    }

    BlendStateDX11 blending;  // 0x00
    AlphaStateDX11 alpha;     // 0x44
};

// What GetResource of a shader returns.
struct ShaderObjectDX11 {
    const void* code;          // 0x00
    unsigned __int64 size;     // 0x08  GUESS
    ID3D11DeviceChild* shader;  // 0x10  the shader of the stage
};

enum { MODE_DRAW, MODE_DISPATCH };

// State that the commands set. The engine compares it with a second one,
// which holds what the context has.
struct StateDX11 {
    StateDX11() : fill_mode(3), cull_face(2), depth_bias(0), slope_bias(0) {}  // sub_1800fbf60

    void Reset();  // to values that no wanted state has, so that everything is bound again

    unsigned int fill_mode;                                       // 0x0000
    unsigned int cull_face;                                       // 0x0004
    unsigned int depth_bias;                                      // 0x0008
    unsigned int slope_bias;                                      // 0x000c
    OutputStateDX11 output;                                       // 0x0010
    DepthStateDX11 depth;                                         // 0x0060
    StencilStateDX11 stencil;                                     // 0x006c
    ID3D11SamplerState* samplers[STAGE_COUNT][SAMPLER_COUNT];     // 0x0090
    ID3D11ShaderResourceView* resources[STAGE_COUNT][RESOURCE_COUNT];  // 0x0390
    ID3D11UnorderedAccessView* access[STAGE_COUNT * ACCESS_COUNT];     // 0x1b90
    unsigned int access_counts[STAGE_COUNT * ACCESS_COUNT];       // 0x1d10  initial counts, -1 keeps
    ID3D11Buffer* vertex_buffers[VERTEX_BUFFER_COUNT];            // 0x1dd0
    unsigned int vertex_offsets[VERTEX_BUFFER_COUNT];             // 0x1e50
    unsigned int vertex_strides[VERTEX_BUFFER_COUNT];             // 0x1e90
    ID3D11Buffer* index_buffer;                                   // 0x1ed0
    unsigned int index_format;                                    // 0x1ed8  DXGI_FORMAT
    void* input_layout;                                           // 0x1ee0  ID3D11InputLayout
    ShaderObjectDX11* vertex_shader;                              // 0x1ee8
    ShaderObjectDX11* pixel_shader;                               // 0x1ef0
    ShaderObjectDX11* compute_shader;                             // 0x1ef8
    SurfaceViews* color_surfaces[COLOR_SURFACE_COUNT];            // 0x1f00
    SurfaceViews* depth_stencil_surface;                          // 0x1f40
    ID3D11RenderTargetView* targets[COLOR_SURFACE_COUNT];         // 0x1f48  what is bound of the surfaces
    ID3D11DepthStencilView* depth_view;                           // 0x1f88
    ShaderConstant constants[CONSTANTS_COUNT][CONSTANT_COUNT];            // 0x1f90
    unsigned int bools[CONSTANTS_COUNT][BOOL_CONSTANT_COUNT];     // 0x3f90
    ID3D11Buffer* constant_buffers[STAGE_COUNT][CONSTANT_BUFFER_COUNT];  // 0x4010
    unsigned char vertex_buffer_count;                            // 0x42b0  to restore after a direct draw
    unsigned int rebind_resources;                                // 0x42b4  the surfaces unbound them all
    unsigned int rebind_access;                                   // 0x42b8
    unsigned int mode;                                            // 0x42bc  MODE_ values
};
static_assert(offsetof(StateDX11, mode) == 0x42bc, "StateDX11");
static_assert(offsetof(StateDX11, constant_buffers) == 0x4010, "StateDX11");
static_assert(offsetof(StateDX11, vertex_buffers) == 0x1dd0, "StateDX11");
static_assert(offsetof(StateDX11, depth_stencil_surface) == 0x1f40, "StateDX11");

// What was set since the last draw. The arrays with a value for each stage
// hold the number of slots to look at; the draws clear the first five, a
// dispatch the last one.
struct StateChangesDX11 {
    void ClearDraw();
    void ClearDispatch();
    void SetAll();

    union {
        struct {                           // 0x00
            unsigned char rasterizer : 1;
            unsigned char depth : 1;
            unsigned char stencil : 1;
            unsigned char blend : 1;
            unsigned char vertex_bools : 1;
            unsigned char pixel_bools : 1;
            unsigned char vertex_sets : 1;  // the buffers of the loose constants
            unsigned char pixel_sets : 1;
        };
        unsigned short all_states;         // 0x00
    };
    unsigned char unk02[2];                // 0x02
    std::bitset<CONSTANT_BLOCK_COUNT> constants[CONSTANTS_COUNT];  // 0x04  blocks with a changed constant
    unsigned char vertex_buffers;          // 0x0c
    unsigned char samplers[STAGE_COUNT];   // 0x0d
    unsigned char resources[STAGE_COUNT];  // 0x13
    unsigned char access[STAGE_COUNT];     // 0x19
    unsigned char unk1f;                   // 0x1f
    unsigned short constant_ends[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT];  // 0x20  registers to look at in the block
    unsigned short bools[CONSTANTS_COUNT];         // 0x40
    unsigned char constant_buffers[STAGE_COUNT];   // 0x44
};

// Platform buffers of the loose constants, one set for each of two frames,
// and the buffers of the direct draws, which are released later.
struct ConstantSetDX11 {
    ~ConstantSetDX11();

    ID3D11Buffer* constants[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT];  // 0x00
    ID3D11Buffer* bools[CONSTANTS_COUNT];                            // 0x80
    ID3D11Buffer* bound[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT + 1];  // 0x90
    std::vector<ID3D11Buffer*> released;                             // 0x120  see Add
};

// A size in registers for each block. GUESS: what the second value is.
struct ConstantBlockDescDX11 {
    unsigned short size;
    unsigned short unk02;
};

class DynamicBuffersDX11 {
public:
    DynamicBuffersDX11();
    void Create(ID3D11Device* device, const ConstantBlockDescDX11 (*blocks)[CONSTANT_BLOCK_COUNT]);
    void Release();
    void ReleaseOld();  // what the current set was given
    void Add(ID3D11Buffer* buffer);  // sub_1800f5240

    ConstantSetDX11 sets[2];  // 0x000
    unsigned int current;     // 0x270
};
static_assert(sizeof(DynamicBuffersDX11) == 0x278, "DynamicBuffersDX11");

struct InputLayoutKeyDX11 {
    void* layout;
    ShaderObjectDX11* shader;
};

// The parts of a std::unordered_map that link-time code generation left as calls.
struct StateMapListDX11 {
    void clear();  // sub_1801004a0
};

struct StateMapDX11 {
    void Init(unsigned __int64 buckets);  // sub_1800fa3d0
    void clear() noexcept {  // as in the library
        list.clear();
        Init(8);
    }

    void* unk00;
    StateMapListDX11 list;  // 0x08
};

// Hash maps from a description to the state object, made on the first use.
template <class Desc, class Object>
class ObjectCacheDX11 {
public:
    ObjectCacheDX11() : unk08(nullptr), active(nullptr), idle(nullptr), cleared(0) {}

    Object* Get(ID3D11Device* device, const Desc& desc);

private:
    friend struct ObjectCachesDX11;

    void Clear() {
        if (enabled) {
            active->clear();
            cleared = 1;
        }
    }
    void Swap() {
        if (enabled) {
            cleared = 0;
            StateMapDX11* map = active;
            active = idle;
            idle = map;
        }
    }

    struct Pool {
        Pool() : unk00(nullptr), unk08(nullptr) {}
        void* unk00;
        void* unk08;
    };

    void* unk00;
    void* unk08;           // 0x08
    Pool pools[2];         // 0x10
    StateMapDX11* active;  // 0x30  used in this frame
    StateMapDX11* idle;    // 0x38  of the frame before
    int cleared;           // 0x40
    int enabled;           // 0x44  GUESS
};

struct ObjectCachesDX11 {
    ObjectCachesDX11();
    void Clear();
    void Swap();

    ObjectCacheDX11<D3D11_RASTERIZER_DESC, ID3D11RasterizerState> rasterizer;             // 0x00  Get: sub_1800f9d30
    ObjectCacheDX11<D3D11_DEPTH_STENCIL_DESC, ID3D11DepthStencilState> depth_stencil;     // 0x48  sub_1800f9ac0
    ObjectCacheDX11<D3D11_BLEND_DESC, ID3D11BlendState> blend;                            // 0x90  sub_1800f9750
    ObjectCacheDX11<InputLayoutKeyDX11, ID3D11InputLayout> input_layout;                  // 0xd8  sub_1800f9450
};

// How the 256 constant registers of a shader are divided into blocks.
struct ConstantBlocksDX11 {
    unsigned short first[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT];  // 0x00
    unsigned short size[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT];   // 0x20
    unsigned char block[CONSTANTS_COUNT][CONSTANT_COUNT];         // 0x40  of each register
};

// Views of a window that the engine owns itself.
struct WindowSurfaceDX11 : RawSurface {
    WindowSurfaceDX11();   // folded with other functions
    ~WindowSurfaceDX11();
};

struct ContextDX11 : EngineContext {
    ContextDX11() {
        device = nullptr;
        context = nullptr;
    }
};

// Measures the GPU time of a frame.
class GpuTimerDX11 {
public:
    enum { MAX_FRAMES = 16 };

    GpuTimerDX11();
    ErrorCode Create(ID3D11Device* device, unsigned int frames);
    float Next(ID3D11DeviceContext* context);  // goes on to the next frame; the seconds of the oldest one
    unsigned int previous() const {
        unsigned int index = 0;
        if (m_count) index = (m_index - 1 + m_count) % m_count;
        return index;
    }

    ID3D11Query* m_begin[MAX_FRAMES];     // 0x000
    ID3D11Query* m_end[MAX_FRAMES];       // 0x080
    ID3D11Query* m_disjoint[MAX_FRAMES];  // 0x100
    unsigned int m_count;                 // 0x180
    unsigned int m_index;                 // 0x184
};

extern const unsigned int kTextureFormatTable[];  // dat_18033ff90, DXGI formats

// Gives back the reference that a recorded command holds.
// cl 19.00 keeps a home slot free for the result of _InterlockedDecrement when
// it is a named local, as retail does.
inline void releaseResource(Resource* resource) {
    long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&resource->m_ref));
    if (count == 0) ResourceManager::GetInstancePtr()->Release(resource);
}

template <class T>
inline T* argPointer(unsigned long long value) {
    CommandArg arg;
    arg.u64 = value;
    return static_cast<T*>(arg.ptr);
}

inline ShaderStage argStage(const unsigned long long& value) { return reinterpret_cast<const CommandArg&>(value).stage; }

class EngineDX11 : public EngineImpl {
public:
    typedef const unsigned long long* Command;  // see CmdUnit

    EngineDX11();
    virtual ~EngineDX11();
    virtual ErrorCode vf01() override;
    virtual void vf02() override;
    virtual ErrorCode Reset() override;
    virtual void vf04() override;
    virtual int vf05(float elapsed) override;
    virtual int vf07() override;
    virtual int NeedsReset() override;
    virtual RawSurface* GetBackBuffer(unsigned int index) override;
    virtual RawSurface* vf22(unsigned int index) override;
    virtual void vf23() override;
    virtual ErrorCode Initialize(const EngineDesc& desc) override;
    virtual void Finalize() override;
    virtual ErrorCode vf34() override;
    virtual ErrorCode vf35() override;
    virtual void vf36() override;
    virtual void vf37(DisplayContext& context) override;
    virtual ErrorCode vf38(const EngineCreateDesc& desc) override;
    virtual void vf39(Afx::DisplayDesc& desc) override;
    virtual void vf40() override;
    virtual void vf41() override;
    virtual void vf42() override;
    virtual void SetWindow(unsigned int index, HWND window);                            // [43]
    virtual void SetContext(ID3D11Device* device, ID3D11DeviceContext* context);        // [44]
    virtual ErrorCode CreateSwapChains();                                               // [45]
    virtual void ReleaseSwapChains();                                                   // [46]

    void SetColorSurface(Command cmd);
    void SetDepthStencilSurface(Command cmd);
    void ApplySurface(Command cmd);
    void ResetSurface(Command cmd);
    void Clear(Command cmd);
    void ClearRWTextureUint(Command cmd);
    void ClearRWTextureFloat(Command cmd);
    void ClearRWGenericBufferUint(Command cmd);
    void ClearRWGenericBufferFloat(Command cmd);
    void CopyStructureCount(Command cmd);
    void SetViewport(Command cmd);
    void SetColorWrite(Command cmd);
    void SetDepthTest(Command cmd);
    void SetDepthWrite(Command cmd);
    void SetDepthFunc(Command cmd);
    void SetAlphaTest(Command cmd);
    void SetAlphaFunc(Command cmd);
    void SetStencilTest(Command cmd);
    void SetStencilFunc(Command cmd);
    void SetStencilMask(Command cmd);
    void SetStencilOp(Command cmd);
    void SetFillMode(Command cmd);
    void SetCullFace(Command cmd);
    void SetDepthBias(Command cmd);
    void SetBlendState(Command cmd);
    void SetSampler(Command cmd);
    void SetAlphaToCoverage(Command cmd);
    void Draw(Command cmd);
    void DrawInstancedIndirect(Command cmd);
    void DrawIndexed(Command cmd);
    void DrawIndexedInstanced(Command cmd);
    void DrawIndexedInstancedIndirect(Command cmd);
    void DrawDirect(Command cmd);
    void DrawIndexedDirect(Command cmd);
    void Dispatch(Command cmd);
    void DispatchIndirect(Command cmd);
    void SetVertexBuffer(Command cmd);
    void SetIndexBuffer(Command cmd);
    void SetInputLayout(Command cmd);
    void SetVertexShader(Command cmd);

    // GE/ShaderCommandsDX11
    void SetPixelShader(Command cmd);
    void SetComputeShader(Command cmd);
    void SetVSConstantFloat(Command cmd);
    void SetVSConstantFloat1(Command cmd);
    void SetVSConstantFloatPointer(Command cmd);
    void SetVSConstantBool(Command cmd);
    void SetPSConstantFloat(Command cmd);
    void SetPSConstantFloat1(Command cmd);
    void SetPSConstantFloatPointer(Command cmd);
    void SetPSConstantBool(Command cmd);
    void SetConstantBuffer(Command cmd);
    void SetConstantBufferRawData(Command cmd);
    void SetTexture(Command cmd);
    void SetRWTexture(Command cmd);
    void SetGenericBuffer(Command cmd);
    void SetRWGenericBuffer(Command cmd);
    void SetRawColorSurface(Command cmd);
    void SetRawDepthStencilSurface(Command cmd);
    void SetRawSampler(Command cmd);
    void SetRawVertexBuffer(Command cmd);
    void SetRawIndexBuffer(Command cmd);
    void SetRawInputLayout(Command cmd);
    void SetRawVertexShader(Command cmd);
    void SetRawPixelShader(Command cmd);
    void SetRawConstantBuffer(Command cmd);
    void SetRawTexture(Command cmd);
    void SetRawRWTexture(Command cmd);
    void SetRawGenericBuffer(Command cmd);
    void SetRawRWGenericBuffer(Command cmd);

    // GE/StateCacheDX11: bind what differs from the bound state.
    void PrepareDispatch();                    // applies the changes of the draws first
    void PrepareDraw();                        // applies the changes of the dispatches first
    void FlushChanges(int mode);
    void ApplyStates();
    void ApplyRasterizer();
    void ApplyDepthStencil();
    void ApplyBlend();
    void ApplySamplers(unsigned int stages);   // stages: a bit for each
    void ApplyResources(unsigned int stages);
    void ApplyAccess(unsigned int stages);
    void ApplyVertexInput(int direct);
    void ApplyVertexShader();
    void ApplyPixelShader();
    void ApplyComputeShader();
    void ApplySurfaces();
    void BindSamplers(int stage, unsigned int first, unsigned int count, ID3D11SamplerState* const* samplers);
    void BindResources(int stage, unsigned int first, unsigned int count, ID3D11ShaderResourceView* const* views);
    void BindAccess(int stage, unsigned int first, unsigned int count, ID3D11UnorderedAccessView* const* views,
                    const unsigned int* initial_counts);

private:
    enum { WINDOW_COUNT = 4 };

    void DrawLastPass(const Afx::DisplayDesc& desc);
    void ApplyDraw(int direct);
    void ApplyDispatch();
    void ApplyChangedSamplers(unsigned int begin, unsigned int end, unsigned int stages);

    ContextDX11 m_context;                // 0x0a08
    DXGI_SWAP_CHAIN_DESC m_swap_descs[WINDOW_COUNT];   // 0x0a18
    D3D_FEATURE_LEVEL m_feature_level;                 // 0x0b38
    HWND m_windows[WINDOW_COUNT];                      // 0x0b40
    WindowSurfaceDX11 m_window_targets[WINDOW_COUNT];  // 0x0b60
    WindowSurfaceDX11 m_window_depths[WINDOW_COUNT];   // 0x0bc0
    IDXGISwapChain* m_swap_chains[WINDOW_COUNT];       // 0x0c20
    ConstantBlocksDX11 m_blocks;          // 0x0c40
    Texture2D* m_window_textures[WINDOW_COUNT];  // 0x0e80  what the frame is drawn to
    Surface* m_window_surfaces[WINDOW_COUNT];    // 0x0ea0
    DeviceWin32Dx11 m_device;             // 0x0ec0  records the last pass
    StaticCmdUnit m_last_commands;        // 0x0ed8
    ID3D11SamplerState* m_last_sampler;   // 0x0f18
    StateChangesDX11 m_changes;           // 0x0f20
    __declspec(align(16)) StateDX11 m_states[2];  // 0x0f70
    StateDX11* m_state;                   // 0x94f0  set by the commands
    StateDX11* m_bound;                   // 0x94f8  what the context has
    DynamicBuffersDX11 m_dynamic;         // 0x9500
    ObjectCachesDX11* m_caches;           // 0x9778
    GpuTimerDX11 m_timer;                 // 0x9780
};

inline void EngineDX11::ApplyDraw(int direct) {
    ApplyStates();
    ApplyResources(STAGES_DRAW);
    ApplyAccess(STAGES_DRAW);
    ApplyVertexInput(direct);
    ApplyVertexShader();
    ApplyPixelShader();
}

inline void StateChangesDX11::ClearDraw() {
    all_states = 0;
    constants[CONSTANTS_VERTEX].reset();
    constants[CONSTANTS_PIXEL].reset();
    vertex_buffers = 0;
    memset(samplers, 0, 5);
    memset(resources, 0, 5);
    memset(access, 0, 5);
    memset(constant_buffers, 0, 5);
}

inline void EngineDX11::ApplyChangedSamplers(unsigned int begin, unsigned int end, unsigned int stages) {
    for (unsigned int stage = begin; stage < end; ++stage) {
        if (m_changes.samplers[stage]) {
            ApplySamplers(stages);
            break;
        }
    }
}

inline void EngineDX11::ApplyDispatch() {
    ApplyResources(STAGES_COMPUTE);
    ApplyAccess(STAGES_COMPUTE);
    ApplyComputeShader();
}

// All but the bools, and no resources, access or constant buffers.
inline void StateChangesDX11::SetAll() {
    rasterizer = 1;
    depth = 1;
    stencil = 1;
    blend = 1;
    vertex_bools = 0;
    pixel_bools = 0;
    vertex_sets = 1;
    pixel_sets = 1;
    constants[CONSTANTS_VERTEX].set();
    constants[CONSTANTS_PIXEL].set();
    vertex_buffers = 0;
    memset(samplers, SAMPLER_COUNT, sizeof(samplers));
    memset(resources, 0, sizeof(resources));
    memset(access, 0, sizeof(access));
    memset(constant_ends, 0, sizeof(constant_ends));
    memset(bools, 0, sizeof(bools));
    memset(constant_buffers, 0, sizeof(constant_buffers));
}

inline void StateChangesDX11::ClearDispatch() {
    memset(&samplers[5], 0, 1);
    memset(&resources[5], 0, 1);
    memset(&access[5], 0, 1);
    memset(&constant_buffers[5], 0, 1);
}

}  // namespace GE
}  // namespace XG
