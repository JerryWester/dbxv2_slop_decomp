#pragma once
// The D3D11 side of the engine, for xgcore only: the state that the recorded
// commands of a device (GE/Device) set, and the functions which carry them out.
// GUESS: every name here. The addresses at 0x18033fd30 are a table of these
// functions; its index is the command id minus 4.
#include "GE/Device.h"
#include <d3d11.h>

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

enum { STAGE_COUNT = 6, SAMPLER_COUNT = 16, VERTEX_BUFFER_COUNT = 16, COLOR_SURFACE_COUNT = 8 };

// State that the commands set. The engine compares it with a second one,
// which holds what the context has.
struct StateDX11 {
    unsigned int fill_mode;                                       // 0x0000
    unsigned int cull_face;                                       // 0x0004
    unsigned int depth_bias;                                      // 0x0008  bits of a float
    unsigned int slope_bias;                                      // 0x000c  bits of a float
    unsigned int blend[COLOR_SURFACE_COUNT];                      // 0x0010
    unsigned int color_write[COLOR_SURFACE_COUNT];                // 0x0030
    unsigned int alpha_to_coverage;                               // 0x0050
    unsigned int alpha_test;                                      // 0x0054
    unsigned int alpha_func;                                      // 0x0058
    unsigned int alpha_ref;                                       // 0x005c
    unsigned int depth_test;                                      // 0x0060
    unsigned int depth_write;                                     // 0x0064
    unsigned int depth_func;                                      // 0x0068
    unsigned int stencil_test;                                    // 0x006c
    unsigned int stencil_func;                                    // 0x0070
    unsigned int stencil_ref;                                     // 0x0074
    unsigned int stencil_func_mask;                               // 0x0078
    unsigned int stencil_mask;                                    // 0x007c
    unsigned int stencil_fail;                                    // 0x0080
    unsigned int stencil_zfail;                                   // 0x0084
    unsigned int stencil_pass;                                    // 0x0088
    ID3D11SamplerState* samplers[STAGE_COUNT][SAMPLER_COUNT];     // 0x0090
    unsigned char unk390[0x1dd0 - 0x390];                         // 0x0390
    ID3D11Buffer* vertex_buffers[VERTEX_BUFFER_COUNT];            // 0x1dd0
    unsigned int vertex_offsets[VERTEX_BUFFER_COUNT];             // 0x1e50
    unsigned int vertex_strides[VERTEX_BUFFER_COUNT];             // 0x1e90
    ID3D11Buffer* index_buffer;                                   // 0x1ed0
    unsigned int index_format;                                    // 0x1ed8  DXGI_FORMAT
    void* input_layout;                                           // 0x1ee0  ID3D11InputLayout
    void* vertex_shader;                                          // 0x1ee8  ID3D11VertexShader
    void* pixel_shader;                                           // 0x1ef0
    void* compute_shader;                                         // 0x1ef8
    SurfaceViews* color_surfaces[COLOR_SURFACE_COUNT];            // 0x1f00
    SurfaceViews* depth_stencil_surface;                          // 0x1f40
};
static_assert(offsetof(StateDX11, vertex_buffers) == 0x1dd0, "StateDX11");
static_assert(offsetof(StateDX11, depth_stencil_surface) == 0x1f40, "StateDX11");

// What was set since the last draw. The arrays with a value for each stage
// hold the number of slots to look at; the draws clear the first five, a
// dispatch the last one.
struct StateChangesDX11 {
    void ClearDraw();
    void ClearDispatch();

    union {
        unsigned char states;              // 0x00  1 rasterizer, 2 depth, 4 stencil, 8 blend
        unsigned short all_states;         // 0x00
    };
    unsigned char unk02[2];                // 0x02
    unsigned int unk04;                    // 0x04
    unsigned int unk08;                    // 0x08
    unsigned char vertex_buffers;          // 0x0c
    unsigned char samplers[STAGE_COUNT];   // 0x0d
    unsigned char unk13[STAGE_COUNT];      // 0x13
    unsigned char unk19[STAGE_COUNT];      // 0x19
    unsigned char unk1f[0x44 - 0x1f];      // 0x1f
    unsigned char unk44[STAGE_COUNT];      // 0x44
};

enum {
    CHANGED_RASTERIZER = 1,
    CHANGED_DEPTH = 2,
    CHANGED_STENCIL = 4,
    CHANGED_BLEND = 8,
};

// Buffers of the direct draws, released later.
class ReleaseListDX11 {
public:
    void Add(ID3D11Buffer* buffer);  // sub_1800f5240
};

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

    // The state cache, not written yet.
    void PrepareDispatch();                         // sub_1800f52f0
    void PrepareDraw();                             // sub_1800f53c0
    void ApplyStates();                             // sub_1800f5580
    void ApplySamplers(unsigned int stages);        // sub_1800f5a80
    void ApplyResources(unsigned int stages);       // sub_1800f5b70
    void ApplyConstantBuffers(unsigned int stages); // sub_1800f5c40
    void ApplyVertexInput(int direct);              // sub_1800f5d00
    void ApplyVertexConstants();                    // sub_1800f5f50
    void ApplyPixelConstants();                     // sub_1800f6210
    void ApplyComputeAccess();                      // sub_1800f6450
    void ApplySurfaces();                           // sub_1800f64f0

private:
    void ApplyDraw(int direct);
    void ApplyDispatch();
    void ApplyChangedSamplers(unsigned int begin, unsigned int end, unsigned int stages);

    unsigned char unk640[0xa08 - 0x640];  // 0x0640
    EngineContext m_context;              // 0x0a08
    unsigned char unka18[0xf20 - 0xa18];  // 0x0a18
    StateChangesDX11 m_changes;           // 0x0f20
    unsigned char unkf6a[0x94f0 - 0xf6c]; // 0x0f6c
    StateDX11* m_state;                   // 0x94f0  set by the commands
    StateDX11* m_bound;                   // 0x94f8  what the context has
    ReleaseListDX11 m_temporaries;        // 0x9500
};

}  // namespace GE
}  // namespace XG
