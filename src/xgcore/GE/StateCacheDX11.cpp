#include "GE/EngineDX11.h"
#include "XG/ComPtr.h"
#include <functional>
#include <stdlib.h>

namespace XG {
namespace GE {

// The object behind GenericBufferViews, see GE/GenericBuffer.
struct PlatformGenericBuffer {
    struct Views {
        ComPtr<ID3D11ShaderResourceView> resource;
        ComPtr<ID3D11UnorderedAccessView> access;
    };

    ~PlatformGenericBuffer();

    ComPtr<ID3D11Buffer> buffer;  // 0x00
    Views raw;                    // 0x08
    Views typed;                  // 0x18
    Views structured;             // 0x28
};

PlatformGenericBuffer::~PlatformGenericBuffer() {}

// Keys of the object caches ---------------------------------------------------------

inline unsigned short packStencilOp(const D3D11_DEPTH_STENCILOP_DESC& desc) {
    unsigned short key = static_cast<unsigned short>(desc.StencilFunc - 1);
    key = static_cast<unsigned short>(key << 4 | static_cast<unsigned short>(desc.StencilPassOp - 1));
    key = static_cast<unsigned short>(key << 4 | static_cast<unsigned short>(desc.StencilDepthFailOp - 1));
    return static_cast<unsigned short>(key << 4) | static_cast<unsigned short>(desc.StencilFailOp - 1);
}

struct DepthStencilKeyDX11 {
    explicit DepthStencilKeyDX11(const D3D11_DEPTH_STENCIL_DESC& desc);

    unsigned long long depth_test : 1;
    unsigned long long depth_write : 1;
    unsigned long long depth_func : 3;
    unsigned long long stencil_test : 1;
    unsigned long long read_mask : 8;
    unsigned long long write_mask : 8;
    unsigned long long front : 15;
    unsigned long long back : 27;
};

DepthStencilKeyDX11::DepthStencilKeyDX11(const D3D11_DEPTH_STENCIL_DESC& desc) {
    depth_test = desc.DepthEnable;
    depth_write = desc.DepthWriteMask;
    depth_func = desc.DepthFunc - 1;
    stencil_test = desc.StencilEnable;
    read_mask = desc.StencilReadMask;
    write_mask = desc.StencilWriteMask;
    front = packStencilOp(desc.FrontFace);
    back = packStencilOp(desc.BackFace) & 0x7fff;
}

// From the lowest bit: source, destination and operation of the colour (5, 5
// and 4 bits), the same of alpha, and the write mask.
inline unsigned int packBlendTarget(const D3D11_RENDER_TARGET_BLEND_DESC& desc) {
    return (((((desc.RenderTargetWriteMask << 4 | (desc.BlendOpAlpha & 0xf)) << 5 | (desc.DestBlendAlpha & 0x1f)) << 5 |
              (desc.SrcBlendAlpha & 0x1f)) << 4 | (desc.BlendOp & 0xf)) << 5 | (desc.DestBlend & 0x1f)) << 5 |
           (desc.SrcBlend & 0x1f);
}

// The targets after the first one.
struct OtherBlendKeysDX11 {
    OtherBlendKeysDX11& Set(const D3D11_BLEND_DESC& desc);

    unsigned int targets[7];
};

OtherBlendKeysDX11& OtherBlendKeysDX11::Set(const D3D11_BLEND_DESC& desc) {
    for (int i = 0; i < 7; ++i) targets[i] = packBlendTarget(desc.RenderTarget[i + 1]);
    return *this;
}

struct BlendKeyDX11 {
    explicit BlendKeyDX11(const D3D11_BLEND_DESC& desc);

    union {
        struct {
            unsigned int target;
            unsigned char enable;  // a bit for each target
        };
        struct {
            unsigned long long : 40;
            unsigned long long alpha_to_coverage : 1;
            unsigned long long independent : 23;
        };
    };
    OtherBlendKeysDX11 others;
};

BlendKeyDX11::BlendKeyDX11(const D3D11_BLEND_DESC& desc) {
    target = packBlendTarget(desc.RenderTarget[0]);
    enable = static_cast<unsigned char>(
        ((((((desc.RenderTarget[7].BlendEnable << 1 | desc.RenderTarget[6].BlendEnable) << 1 |
             desc.RenderTarget[5].BlendEnable) << 1 | desc.RenderTarget[4].BlendEnable) << 1 |
           desc.RenderTarget[3].BlendEnable) << 1 | desc.RenderTarget[2].BlendEnable) << 1 |
         desc.RenderTarget[1].BlendEnable) << 1 | desc.RenderTarget[0].BlendEnable);
    alpha_to_coverage = desc.AlphaToCoverageEnable;
    independent = desc.IndependentBlendEnable & 1;
    others.Set(desc);
}

inline InputLayoutKeyDX11 makeKey(void* layout, ShaderObjectDX11* shader) {
    InputLayoutKeyDX11 key = {layout, shader};
    return key;
}

struct InputLayoutHashDX11 {
    size_t operator()(const InputLayoutKeyDX11& key) const;
};

size_t InputLayoutHashDX11::operator()(const InputLayoutKeyDX11& key) const {
    return _rotl64(std::hash<void*>()(key.layout), 1) ^ std::hash<ShaderObjectDX11*>()(key.shader);
}

// Order of draws and dispatches --------------------------------------------------------

void EngineDX11::PrepareDispatch() {
    m_bound->mode = m_state->mode;
    m_state->mode = MODE_DISPATCH;
    if (m_bound->mode == MODE_DRAW) {
        ApplyStates();
        ApplyResources(STAGES_DRAW);
        ApplyAccess(STAGES_DRAW);
        ApplyVertexInput(0);
        ApplyVertexShader();
        ApplyPixelShader();
        m_changes.ClearDraw();
    }
}

void EngineDX11::PrepareDraw() {
    m_bound->mode = m_state->mode;
    m_state->mode = MODE_DRAW;
    if (m_bound->mode == MODE_DISPATCH) {
        for (unsigned int stage = STAGE_COMPUTE_DX11; stage < STAGE_COUNT; ++stage) {
            if (m_changes.samplers[stage]) {
                ApplySamplers(STAGES_COMPUTE);
                break;
            }
        }
        ApplyResources(STAGES_COMPUTE);
        ApplyAccess(STAGES_COMPUTE);
        ApplyComputeShader();
        m_changes.ClearDispatch();
    }
}

void EngineDX11::FlushChanges(int mode) {
    switch (mode) {
    case MODE_DRAW:
        ApplyStates();
        ApplyResources(STAGES_DRAW);
        ApplyAccess(STAGES_DRAW);
        ApplyVertexInput(0);
        ApplyVertexShader();
        ApplyPixelShader();
        m_changes.ClearDraw();
        break;
    case MODE_DISPATCH:
        for (unsigned int stage = STAGE_COMPUTE_DX11; stage < STAGE_COUNT; ++stage) {
            if (m_changes.samplers[stage]) {
                ApplySamplers(STAGES_COMPUTE);
                break;
            }
        }
        ApplyResources(STAGES_COMPUTE);
        ApplyAccess(STAGES_COMPUTE);
        ApplyComputeShader();
        m_changes.ClearDispatch();
        break;
    }
}

// Render states --------------------------------------------------------------------------

void EngineDX11::ApplyStates() {
    if (m_changes.rasterizer) ApplyRasterizer();
    if (m_changes.depth || m_changes.stencil) ApplyDepthStencil();
    if (m_changes.blend) ApplyBlend();
    for (unsigned int stage = STAGE_VERTEX_DX11; stage < STAGE_COMPUTE_DX11; ++stage) {
        if (m_changes.samplers[stage]) {
            ApplySamplers(STAGES_DRAW);
            break;
        }
    }
}

void EngineDX11::ApplyRasterizer() {
    StateDX11* bound = m_bound;
    const StateDX11* state = m_state;
    if (bound->fill_mode != state->fill_mode || bound->cull_face != state->cull_face ||
        bound->depth_bias != state->depth_bias || bound->slope_bias != state->slope_bias) {
        bound->fill_mode = state->fill_mode;
        bound->cull_face = state->cull_face;
        bound->depth_bias = state->depth_bias;
        bound->slope_bias = state->slope_bias;

        D3D11_RASTERIZER_DESC desc = {};
        desc.FillMode = static_cast<D3D11_FILL_MODE>(state->fill_mode);
        switch (state->cull_face) {
        case 0: desc.CullMode = D3D11_CULL_NONE; break;
        case 1: desc.CullMode = D3D11_CULL_BACK; break;
        case 2: desc.CullMode = D3D11_CULL_FRONT; break;
        }
        desc.FrontCounterClockwise = TRUE;
        desc.DepthBias = static_cast<int>(state->depth_bias);
        desc.DepthBiasClamp = 0.0f;
        desc.SlopeScaledDepthBias = static_cast<float>(state->slope_bias);
        desc.DepthClipEnable = TRUE;
        desc.ScissorEnable = FALSE;
        desc.MultisampleEnable = FALSE;
        desc.AntialiasedLineEnable = FALSE;
        ID3D11RasterizerState* object = m_caches->rasterizer.Get(m_context.device, desc);
        m_context.context->RSSetState(object);
    }
}

void EngineDX11::ApplyDepthStencil() {
    const StateDX11* state = m_state;
    StateDX11* bound = m_bound;
    if (bound->depth.test != state->depth.test || bound->depth.write != state->depth.write ||
        bound->depth.func != state->depth.func || bound->stencil.test != state->stencil.test ||
        bound->stencil.func != state->stencil.func || bound->stencil.ref != state->stencil.ref ||
        bound->stencil.func_mask != state->stencil.func_mask || bound->stencil.mask != state->stencil.mask ||
        bound->stencil.fail != state->stencil.fail || bound->stencil.zfail != state->stencil.zfail ||
        bound->stencil.pass != state->stencil.pass) {
        bound->depth = state->depth;
        bound->stencil = state->stencil;

        D3D11_DEPTH_STENCIL_DESC desc = {};
        desc.DepthEnable = state->depth.test;
        desc.DepthWriteMask = static_cast<D3D11_DEPTH_WRITE_MASK>(state->depth.write);
        desc.DepthFunc = static_cast<D3D11_COMPARISON_FUNC>(state->depth.func);
        desc.StencilEnable = state->stencil.test;
        desc.StencilReadMask = static_cast<unsigned char>(state->stencil.func_mask);
        desc.StencilWriteMask = static_cast<unsigned char>(state->stencil.mask);
        desc.FrontFace.StencilFailOp = static_cast<D3D11_STENCIL_OP>(state->stencil.fail);
        desc.FrontFace.StencilDepthFailOp = static_cast<D3D11_STENCIL_OP>(state->stencil.zfail);
        desc.FrontFace.StencilPassOp = static_cast<D3D11_STENCIL_OP>(state->stencil.pass);
        desc.FrontFace.StencilFunc = static_cast<D3D11_COMPARISON_FUNC>(state->stencil.func);
        desc.BackFace.StencilFailOp = static_cast<D3D11_STENCIL_OP>(state->stencil.fail);
        desc.BackFace.StencilDepthFailOp = static_cast<D3D11_STENCIL_OP>(state->stencil.zfail);
        desc.BackFace.StencilPassOp = static_cast<D3D11_STENCIL_OP>(state->stencil.pass);
        desc.BackFace.StencilFunc = static_cast<D3D11_COMPARISON_FUNC>(state->stencil.func);
        ID3D11DepthStencilState* object = m_caches->depth_stencil.Get(m_context.device, desc);
        m_context.context->OMSetDepthStencilState(object, state->stencil.ref);
    }
}

// Source one, destination zero, for the colour and for alpha.
enum { BLEND_OFF = 0x01220122 };

void EngineDX11::ApplyBlend() {
    const OutputStateDX11& state = m_state->output;
    StateDX11* bound = m_bound;
    int changed = bound->output.blending.alpha_to_coverage != state.blending.alpha_to_coverage;
    if (bound->output.blending.alpha_to_coverage == state.blending.alpha_to_coverage) {
        for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
            if (bound->output.blending.blend[i].value != state.blending.blend[i].value ||
                bound->output.blending.color_write[i] != state.blending.color_write[i]) {
                changed = 1;
                break;
            }
        }
    }
    if (changed) {
        bound->output.blending = state.blending;

        D3D11_BLEND_DESC desc = {};
        desc.AlphaToCoverageEnable = state.blending.alpha_to_coverage;
        desc.IndependentBlendEnable = TRUE;
        for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
            const BlendValueDX11& blend = state.blending.blend[i];
            desc.RenderTarget[i].BlendEnable = blend.value != BLEND_OFF;
            desc.RenderTarget[i].BlendOp = static_cast<D3D11_BLEND_OP>(blend.op);
            desc.RenderTarget[i].BlendOpAlpha = static_cast<D3D11_BLEND_OP>(blend.op_alpha);
            desc.RenderTarget[i].SrcBlend = static_cast<D3D11_BLEND>(blend.src);
            desc.RenderTarget[i].DestBlend = static_cast<D3D11_BLEND>(blend.dst);
            desc.RenderTarget[i].SrcBlendAlpha = static_cast<D3D11_BLEND>(blend.src_alpha);
            desc.RenderTarget[i].DestBlendAlpha = static_cast<D3D11_BLEND>(blend.dst_alpha);
            desc.RenderTarget[i].RenderTargetWriteMask = static_cast<unsigned char>(state.blending.color_write[i]);
        }
        ID3D11BlendState* object = m_caches->blend.Get(m_context.device, desc);
        m_context.context->OMSetBlendState(object, nullptr, 0xffffffff);
    }
    if (bound->output.alpha.test != state.alpha.test) bound->output.alpha.test = state.alpha.test;
    if (bound->output.alpha.func != state.alpha.func || bound->output.alpha.ref != state.alpha.ref) {
        bound->output.alpha.func = state.alpha.func;
        bound->output.alpha.ref = state.alpha.ref;
    }
}

// Objects of a stage ------------------------------------------------------------------------

static const int kStages[] = {STAGE_VERTEX_DX11, STAGE_PIXEL_DX11, STAGE_COMPUTE_DX11};  // dat_180357158

void EngineDX11::ApplySamplers(unsigned int stages) {
    for (unsigned int i = 0; i < 3; ++i) {
        if (stages & (1 << kStages[i])) {
            for (unsigned int slot = 0; slot < m_changes.samplers[kStages[i]]; ++slot) {
                if (m_bound->samplers[kStages[i]][slot] != m_state->samplers[kStages[i]][slot]) {
                    m_bound->samplers[kStages[i]][slot] = m_state->samplers[kStages[i]][slot];
                    BindSamplers(kStages[i], slot, 1, &m_state->samplers[kStages[i]][slot]);
                }
            }
        }
    }
}

void EngineDX11::ApplyResources(unsigned int stages) {
    const int all[] = {STAGE_VERTEX_DX11, STAGE_PIXEL_DX11, STAGE_COMPUTE_DX11};
    for (unsigned int i = 0; i < 3; ++i) {
        int stage = all[i];
        if (stages & (1 << stage)) {
            unsigned int count = m_changes.resources[stage];
            if (m_state->rebind_resources) count = RESOURCE_COUNT;
            BindResources(stage, 0, count, m_state->resources[stage]);
        }
    }
    m_state->rebind_resources = 0;
}

void EngineDX11::ApplyAccess(unsigned int stages) {
    const int all[] = {STAGE_PIXEL_DX11, STAGE_COMPUTE_DX11};
    for (unsigned int i = 0; i < 2; ++i) {
        int stage = all[i];
        if (stages & (1 << stage)) {
            unsigned int count = m_changes.access[stage];
            if (m_state->rebind_access) count = ACCESS_COUNT;
            BindAccess(stage, 0, count, &m_state->access[stage * ACCESS_COUNT],
                       &m_state->access_counts[stage * ACCESS_COUNT]);
        }
    }
    m_state->rebind_access = 0;
}

// A direct draw uses only the first vertex buffer; the number of the others is
// kept, so that the next normal draw binds them again.
void EngineDX11::ApplyVertexInput(int direct) {
    unsigned char set = m_changes.vertex_buffers;
    unsigned char count = set;
    if (direct) {
        count = 1;
        if (m_state->vertex_buffer_count < set) m_state->vertex_buffer_count = set;
    } else {
        unsigned char kept = m_state->vertex_buffer_count;
        if (count < kept) {
            count = kept;
            m_bound->vertex_buffer_count = kept;
            m_state->vertex_buffer_count = 0;
        }
    }

    int changed = 0;
    ID3D11Buffer* buffers[VERTEX_BUFFER_COUNT] = {};
    unsigned int strides[VERTEX_BUFFER_COUNT] = {};
    unsigned int offsets[VERTEX_BUFFER_COUNT] = {};
    for (int i = 0; i < count; ++i) {
        if (m_bound->vertex_buffers[i] != m_state->vertex_buffers[i]) {
            m_bound->vertex_buffers[i] = m_state->vertex_buffers[i];
            changed = 1;
        }
        if (m_state->vertex_buffers[i]) {
            buffers[i] = m_state->vertex_buffers[i];
            strides[i] = m_state->vertex_strides[i];
            offsets[i] = m_state->vertex_offsets[i];
        }
    }
    if (changed) m_context.context->IASetVertexBuffers(0, count, buffers, strides, offsets);

    if (m_bound->index_buffer != m_state->index_buffer) {
        m_bound->index_buffer = m_state->index_buffer;
        if (m_state->index_buffer) {
            m_context.context->IASetIndexBuffer(m_state->index_buffer, static_cast<DXGI_FORMAT>(m_state->index_format),
                                                0);
        }
    }
}

// Shaders and their loose constants -----------------------------------------------------------

#define UPLOAD_CONSTANTS(KIND)                                                                                    \
    for (unsigned int i = 0; i < CONSTANT_BLOCK_COUNT; ++i) {                                                     \
        if (m_blocks.size[KIND][i] && m_changes.constants[KIND].test(i)) {                                        \
            ID3D11Buffer* buffer = m_dynamic.sets[m_dynamic.current].constants[KIND][i];                          \
            unsigned short count = m_changes.constant_ends[KIND][i];                                              \
            D3D11_MAPPED_SUBRESOURCE mapped;                                                                      \
            if (SUCCEEDED(m_context.context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {              \
                memcpy(mapped.pData, &m_state->constants[KIND][m_blocks.first[KIND][i]],                          \
                       count * sizeof(ShaderConstant));                                                           \
                m_context.context->Unmap(buffer, 0);                                                              \
            }                                                                                                     \
        }                                                                                                         \
    }

#define UPLOAD_BOOLS(KIND, CHANGED)                                                                               \
    if (m_changes.CHANGED) {                                                                                      \
        ID3D11Buffer* buffer = m_dynamic.sets[m_dynamic.current].bools[KIND];                                     \
        unsigned short count = m_changes.bools[KIND];                                                             \
        D3D11_MAPPED_SUBRESOURCE mapped;                                                                          \
        if (SUCCEEDED(m_context.context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {                  \
            memcpy(mapped.pData, m_state->bools[KIND], count * sizeof(unsigned int));                             \
            m_context.context->Unmap(buffer, 0);                                                                  \
        }                                                                                                         \
    }

void EngineDX11::ApplyVertexShader() {
    if (m_bound->input_layout != m_state->input_layout || m_bound->vertex_shader != m_state->vertex_shader) {
        m_bound->input_layout = m_state->input_layout;
        InputLayoutKeyDX11 key = makeKey(m_state->input_layout, m_state->vertex_shader);
        ID3D11InputLayout* object = m_caches->input_layout.Get(m_context.device, key);
        m_context.context->IASetInputLayout(object);
    }
    if (m_bound->vertex_shader != m_state->vertex_shader) {
        m_bound->vertex_shader = m_state->vertex_shader;
        m_context.context->VSSetShader(static_cast<ID3D11VertexShader*>(m_state->vertex_shader->shader), nullptr, 0);
    }
    UPLOAD_CONSTANTS(CONSTANTS_VERTEX)
    UPLOAD_BOOLS(CONSTANTS_VERTEX, vertex_bools)
    if (m_changes.vertex_sets) {
        m_context.context->VSSetConstantBuffers(0, CONSTANT_BLOCK_COUNT + 1,
                                                m_dynamic.sets[m_dynamic.current].bound[CONSTANTS_VERTEX]);
    }
}

void EngineDX11::ApplyPixelShader() {
    if (m_bound->pixel_shader != m_state->pixel_shader) {
        m_bound->pixel_shader = m_state->pixel_shader;
        m_context.context->PSSetShader(static_cast<ID3D11PixelShader*>(m_state->pixel_shader->shader), nullptr, 0);
    }
    UPLOAD_CONSTANTS(CONSTANTS_PIXEL)
    UPLOAD_BOOLS(CONSTANTS_PIXEL, pixel_bools)
    if (m_changes.pixel_sets) {
        m_context.context->PSSetConstantBuffers(0, CONSTANT_BLOCK_COUNT + 1,
                                                m_dynamic.sets[m_dynamic.current].bound[CONSTANTS_PIXEL]);
    }
}

void EngineDX11::ApplyComputeShader() {
    if (m_bound->compute_shader != m_state->compute_shader) {
        m_bound->compute_shader = m_state->compute_shader;
        m_context.context->CSSetShader(static_cast<ID3D11ComputeShader*>(m_state->compute_shader->shader), nullptr, 0);
    }
    unsigned char count = m_changes.constant_buffers[STAGE_COMPUTE_DX11];
    if (count) m_context.context->CSSetConstantBuffers(0, count, m_state->constant_buffers[STAGE_COMPUTE_DX11]);
}

// Surfaces --------------------------------------------------------------------------------------

// Unbinds all resources and unordered views before the targets are changed;
// the next draw or dispatch binds them again.
void EngineDX11::ApplySurfaces() {
    int changed = 0;
    for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
        if (m_bound->color_surfaces[i] != m_state->color_surfaces[i]) {
            m_bound->color_surfaces[i] = m_state->color_surfaces[i];
            changed = 1;
        }
    }
    if (m_bound->depth_stencil_surface != m_state->depth_stencil_surface) {
        m_bound->depth_stencil_surface = m_state->depth_stencil_surface;
        changed = 1;
    }
    if (!changed) return;

    for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
        if (m_bound->color_surfaces[i] != m_state->color_surfaces[i])
            m_bound->color_surfaces[i] = m_state->color_surfaces[i];
    }
    if (m_bound->depth_stencil_surface != m_state->depth_stencil_surface)
        m_bound->depth_stencil_surface = m_state->depth_stencil_surface;

    ID3D11RenderTargetView* targets[COLOR_SURFACE_COUNT] = {};
    for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
        if (m_state->color_surfaces[i]) targets[i] = m_state->color_surfaces[i]->target;
    }
    ID3D11DepthStencilView* depth = nullptr;
    if (m_state->depth_stencil_surface) depth = m_state->depth_stencil_surface->depth;

    ID3D11ShaderResourceView* resources[RESOURCE_COUNT] = {};
    ID3D11UnorderedAccessView* access[ACCESS_COUNT] = {};
    const int resource_stages[] = {STAGE_VERTEX_DX11, STAGE_PIXEL_DX11, STAGE_COMPUTE_DX11};
    const int access_stages[] = {STAGE_PIXEL_DX11, STAGE_COMPUTE_DX11};
    for (unsigned int i = 0; i < 3; ++i) BindResources(resource_stages[i], 0, RESOURCE_COUNT, resources);
    for (unsigned int i = 0; i < 2; ++i) BindAccess(access_stages[i], 0, ACCESS_COUNT, access, nullptr);
    m_state->rebind_resources = 1;
    m_state->rebind_access = 1;

    m_context.context->OMSetRenderTargets(COLOR_SURFACE_COUNT, targets, depth);
    for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) m_state->targets[i] = targets[i];
    m_state->depth_view = depth;
}

void EngineDX11::BindSamplers(int stage, unsigned int first, unsigned int count, ID3D11SamplerState* const* samplers) {
    switch (stage) {
    case STAGE_VERTEX_DX11: m_context.context->VSSetSamplers(first, count, samplers); break;
    case STAGE_HULL_DX11: m_context.context->HSSetSamplers(first, count, samplers); break;
    case STAGE_DOMAIN_DX11: m_context.context->DSSetSamplers(first, count, samplers); break;
    case STAGE_GEOMETRY_DX11: m_context.context->GSSetSamplers(first, count, samplers); break;
    case STAGE_PIXEL_DX11: m_context.context->PSSetSamplers(first, count, samplers); break;
    case STAGE_COMPUTE_DX11: m_context.context->CSSetSamplers(first, count, samplers); break;
    }
}

void EngineDX11::BindResources(int stage, unsigned int first, unsigned int count,
                               ID3D11ShaderResourceView* const* views) {
    if (!count) return;
    switch (stage) {
    case STAGE_VERTEX_DX11: m_context.context->VSSetShaderResources(first, count, views); break;
    case STAGE_HULL_DX11: m_context.context->HSSetShaderResources(first, count, views); break;
    case STAGE_DOMAIN_DX11: m_context.context->DSSetShaderResources(first, count, views); break;
    case STAGE_GEOMETRY_DX11: m_context.context->GSSetShaderResources(first, count, views); break;
    case STAGE_PIXEL_DX11: m_context.context->PSSetShaderResources(first, count, views); break;
    case STAGE_COMPUTE_DX11: m_context.context->CSSetShaderResources(first, count, views); break;
    }
}

// The unordered views of the pixel shader share their slots with the targets
// and come after the last one.
void EngineDX11::BindAccess(int stage, unsigned int first, unsigned int count, ID3D11UnorderedAccessView* const* views,
                            const unsigned int* initial_counts) {
    if (!count) return;
    switch (stage) {
    case STAGE_PIXEL_DX11: {
        unsigned int targets = 0;
        for (int i = COLOR_SURFACE_COUNT - 1; i >= 0; --i) {
            if (m_state->color_surfaces[i]) {
                targets = i + 1;
                break;
            }
        }
        if (targets + count > ACCESS_COUNT) count = ACCESS_COUNT - targets;
        m_context.context->OMSetRenderTargetsAndUnorderedAccessViews(targets, m_state->targets, m_state->depth_view,
                                                                     targets, count, views, initial_counts);
        break;
    }
    case STAGE_COMPUTE_DX11:
        m_context.context->CSSetUnorderedAccessViews(first, count, views, initial_counts);
        break;
    }
}

}  // namespace GE
}  // namespace XG
