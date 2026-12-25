#pragma once
// The D3D11 side of the engine, for xgcore only: the state that the recorded
// commands of a device (GE/Device) set, and the functions which carry them out.
// GUESS: every name here. The addresses at 0x18033fd30 are a table of these
// functions; its index is the command id minus 4.
#include "GE/Device.h"
#include <d3d11.h>
#include <intrin.h>
#include <string.h>
#include <bitset>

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

struct ShaderConstant {
    float value[4];
};

struct DepthStateDX11 {
    unsigned int test;   // 0x00
    unsigned int write;  // 0x04
    unsigned int func;   // 0x08
};

struct StencilStateDX11 {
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
    BlendValueDX11 blend[COLOR_SURFACE_COUNT];      // 0x00
    unsigned int color_write[COLOR_SURFACE_COUNT];  // 0x20
    unsigned int alpha_to_coverage;                 // 0x40
};

struct AlphaStateDX11 {
    unsigned int test;  // 0x00
    unsigned int func;  // 0x04
    unsigned int ref;   // 0x08
};

struct OutputStateDX11 {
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
    ID3D11Buffer* constants[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT];  // 0x00
    ID3D11Buffer* bools[CONSTANTS_COUNT];                            // 0x80
    ID3D11Buffer* bound[CONSTANTS_COUNT][CONSTANT_BLOCK_COUNT + 1];  // 0x90
    unsigned char unk120[0x18];                                      // 0x120  GUESS: the list of Add
};

class DynamicBuffersDX11 {
public:
    void Add(ID3D11Buffer* buffer);  // sub_1800f5240

    ConstantSetDX11 sets[2];  // 0x000
    unsigned int current;     // 0x270
};
static_assert(sizeof(DynamicBuffersDX11) == 0x278, "DynamicBuffersDX11");

struct InputLayoutKeyDX11 {
    void* layout;
    ShaderObjectDX11* shader;
};

// Hash maps from a description to the state object, made on the first use.
template <class Desc, class Object>
class ObjectCacheDX11 {
public:
    Object* Get(ID3D11Device* device, const Desc& desc);

private:
    unsigned char unk00[0x48];
};

struct ObjectCachesDX11 {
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

extern const unsigned int kTextureFormatTable[];  // dat_18033ff90, DXGI formats

// Gives back the reference that a recorded command holds.
inline unsigned int releaseResource(Resource* resource) {
    unsigned int count = _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&resource->m_ref), -1);
    if (count == 1) ResourceManager::GetInstancePtr()->Release(resource);
    return count;
}

template <class T>
inline T* argPointer(unsigned long long value) {
    CommandArg arg;
    arg.u64 = value;
    return static_cast<T*>(arg.ptr);
}

inline ShaderStage argStage(const unsigned long long& value) { return reinterpret_cast<const CommandArg&>(value).stage; }

class EngineDX11 : public Engine {
public:
    typedef const unsigned long long* Command;  // see CmdUnit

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
    void ApplyDraw(int direct);
    void ApplyDispatch();
    void ApplyChangedSamplers(unsigned int begin, unsigned int end, unsigned int stages);

    unsigned char unk640[0xa08 - 0x640];  // 0x0640
    EngineContext m_context;              // 0x0a08
    unsigned char unka18[0xc40 - 0xa18];  // 0x0a18
    ConstantBlocksDX11 m_blocks;          // 0x0c40
    unsigned char unke80[0xf20 - 0xe80];  // 0x0e80
    StateChangesDX11 m_changes;           // 0x0f20
    unsigned char unkf6a[0x94f0 - 0xf6c]; // 0x0f6c
    StateDX11* m_state;                   // 0x94f0  set by the commands
    StateDX11* m_bound;                   // 0x94f8  what the context has
    DynamicBuffersDX11 m_dynamic;         // 0x9500
    ObjectCachesDX11* m_caches;           // 0x9778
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

inline void StateChangesDX11::ClearDispatch() {
    memset(&samplers[5], 0, 1);
    memset(&resources[5], 0, 1);
    memset(&access[5], 0, 1);
    memset(&constant_buffers[5], 0, 1);
}

}  // namespace GE
}  // namespace XG
