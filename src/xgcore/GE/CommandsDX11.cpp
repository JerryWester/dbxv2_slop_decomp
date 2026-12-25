#include "GE/EngineDX11.h"
#include <intrin.h>
#include <string.h>

namespace XG {
namespace GE {

extern const unsigned int kTextureFormatTable[];  // dat_18033ff90, DXGI formats

namespace {

// Gives back the reference that the recorded command holds.
inline unsigned int releaseResource(Resource* resource) {
    unsigned int count = _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&resource->m_ref), -1);
    if (count == 1) ResourceManager::GetInstancePtr()->Release(resource);
    return count;
}

inline float argFloat(unsigned long long value) {
    CommandArg arg;
    arg.u64 = value;
    return arg.f;
}

template <class T>
inline T* argPointer(unsigned long long value) {
    CommandArg arg;
    arg.u64 = value;
    return static_cast<T*>(arg.ptr);
}

inline unsigned int vertexCount(D3D11_PRIMITIVE_TOPOLOGY type, unsigned int primitives) {
    switch (type) {
    case D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED:
    case D3D11_PRIMITIVE_TOPOLOGY_LINELIST:
        return primitives * 2;
    case D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP:
        return primitives + 1;
    case D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST:
        return primitives * 3;
    case D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP:
        return primitives + 2;
    }
    return 0;
}

inline ID3D11UnorderedAccessView* accessView(GenericBufferViews* views, GenericBufferType type) {
    ID3D11UnorderedAccessView* view = nullptr;
    switch (static_cast<int>(type)) {
    case 0: view = views->views[0].access; break;
    case 1: view = views->views[1].access; break;
    case 2: view = views->views[2].access; break;
    }
    return view;
}

}  // namespace

inline void EngineDX11::ApplyDraw(int direct) {
    PrepareDraw();
    ApplyStates();
    ApplyResources(0x1f);
    ApplyConstantBuffers(0x1f);
    ApplyVertexInput(direct);
    ApplyVertexConstants();
    ApplyPixelConstants();
}

inline void StateChangesDX11::ClearDraw() {
    all_states = 0;
    unk04 = 0;
    unk08 = 0;
    vertex_buffers = 0;
    memset(samplers, 0, 5);
    memset(unk13, 0, 5);
    memset(unk19, 0, 5);
    memset(unk44, 0, 5);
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
    ApplyResources(0x20);
    ApplyConstantBuffers(0x20);
    ApplyComputeAccess();
}

inline void StateChangesDX11::ClearDispatch() {
    memset(&samplers[5], 0, 1);
    memset(&unk13[5], 0, 1);
    memset(&unk19[5], 0, 1);
    memset(&unk44[5], 0, 1);
}

// Surfaces ---------------------------------------------------------------------

void EngineDX11::SetColorSurface(Command cmd) {
    Surface* surface = argPointer<Surface>(cmd[2]);
    if (surface) {
        releaseResource(surface);
        m_state->color_surfaces[cmd[1]] = static_cast<SurfaceViews*>(surface->GetResource());
    }
}

void EngineDX11::SetDepthStencilSurface(Command cmd) {
    Surface* surface = argPointer<Surface>(cmd[1]);
    if (surface) {
        releaseResource(surface);
        m_state->depth_stencil_surface = static_cast<SurfaceViews*>(surface->GetResource());
    }
}

void EngineDX11::ApplySurface(Command) { ApplySurfaces(); }

void EngineDX11::ResetSurface(Command cmd) {
    unsigned int window = static_cast<unsigned int>(cmd[1]);
    m_state->color_surfaces[0] = reinterpret_cast<SurfaceViews*>(GetBackBuffer(window));
    for (unsigned int i = 1; i < COLOR_SURFACE_COUNT; ++i) m_state->color_surfaces[i] = nullptr;
    m_state->depth_stencil_surface = reinterpret_cast<SurfaceViews*>(vf22(window));
    ApplySurfaces();
}

void EngineDX11::Clear(Command cmd) {
    unsigned long long flags = cmd[1];
    int stencil = (flags >> 5) & 1;
    int depth = (flags >> 4) & 1;
    if (flags & 0xf) {
        float color[4] = {argFloat(cmd[2]), argFloat(cmd[3]), argFloat(cmd[4]), argFloat(cmd[5])};
        for (int i = 0; i < COLOR_SURFACE_COUNT; ++i) {
            if (m_state->color_surfaces[i])
                m_context.context->ClearRenderTargetView(m_state->color_surfaces[i]->target, color);
        }
    }
    if (stencil | depth) {
        unsigned int clear = 0;
        if (depth) clear |= D3D11_CLEAR_DEPTH;
        if (stencil) clear |= D3D11_CLEAR_STENCIL;
        float value = argFloat(cmd[6]);
        if (m_state->depth_stencil_surface) {
            m_context.context->ClearDepthStencilView(m_state->depth_stencil_surface->depth, clear, value,
                                                     static_cast<unsigned char>(cmd[7]));
        }
    }
}

void EngineDX11::ClearRWTextureUint(Command cmd) {
    Texture2D* texture = argPointer<Texture2D>(cmd[1]);
    if (texture) {
        releaseResource(texture);
        PlatformResource* platform = static_cast<PlatformResource*>(texture->GetPlatformResource());
        m_context.context->ClearUnorderedAccessViewUint(static_cast<ID3D11UnorderedAccessView*>(platform->unk10),
                                                        reinterpret_cast<const unsigned int*>(&cmd[2]));
    }
}

void EngineDX11::ClearRWTextureFloat(Command cmd) {
    Texture2D* texture = argPointer<Texture2D>(cmd[1]);
    if (texture) {
        releaseResource(texture);
        PlatformResource* platform = static_cast<PlatformResource*>(texture->GetPlatformResource());
        m_context.context->ClearUnorderedAccessViewFloat(static_cast<ID3D11UnorderedAccessView*>(platform->unk10),
                                                         reinterpret_cast<const float*>(&cmd[2]));
    }
}

void EngineDX11::ClearRWGenericBufferUint(Command cmd) {
    GenericBuffer* buffer = argPointer<GenericBuffer>(cmd[1]);
    if (buffer) {
        releaseResource(buffer);
        GenericBufferViews* views = static_cast<GenericBufferViews*>(buffer->GetPlatformResource());
        ID3D11UnorderedAccessView* view = accessView(views, reinterpret_cast<const CommandArg&>(cmd[2]).buffer_type);
        m_context.context->ClearUnorderedAccessViewUint(view, reinterpret_cast<const unsigned int*>(&cmd[3]));
    }
}

void EngineDX11::ClearRWGenericBufferFloat(Command cmd) {
    GenericBuffer* buffer = argPointer<GenericBuffer>(cmd[1]);
    if (buffer) {
        releaseResource(buffer);
        GenericBufferViews* views = static_cast<GenericBufferViews*>(buffer->GetPlatformResource());
        ID3D11UnorderedAccessView* view = accessView(views, reinterpret_cast<const CommandArg&>(cmd[2]).buffer_type);
        m_context.context->ClearUnorderedAccessViewFloat(view, reinterpret_cast<const float*>(&cmd[3]));
    }
}

void EngineDX11::CopyStructureCount(Command cmd) {
    GenericBuffer* dst = argPointer<GenericBuffer>(cmd[1]);
    if (dst && cmd[3]) {
        unsigned int offset = static_cast<unsigned int>(cmd[2]);
        releaseResource(dst);
        ID3D11Buffer* buffer = static_cast<GenericBufferViews*>(dst->GetPlatformResource())->buffer;
        GenericBuffer* src = argPointer<GenericBuffer>(cmd[3]);
        releaseResource(src);
        GenericBufferViews* views = static_cast<GenericBufferViews*>(src->GetPlatformResource());
        m_context.context->CopyStructureCount(buffer, offset, views->views[2].access);
    }
}

// Render states ----------------------------------------------------------------

void EngineDX11::SetViewport(Command cmd) {
    D3D11_VIEWPORT viewport;
    viewport.TopLeftX = static_cast<float>(cmd[1] >> 16);
    viewport.TopLeftY = static_cast<float>(cmd[1] & 0xffff);
    viewport.Width = static_cast<float>(cmd[2] >> 16);
    viewport.Height = static_cast<float>(cmd[2] & 0xffff);
    viewport.MinDepth = argFloat(cmd[3]);
    viewport.MaxDepth = argFloat(cmd[4]);
    m_context.context->RSSetViewports(1, &viewport);
}

void EngineDX11::SetColorWrite(Command cmd) {
    m_state->color_write[cmd[1]] = static_cast<unsigned int>(cmd[2]);
    m_changes.states |= CHANGED_BLEND;
}

#define SET_STATE(NAME, FIELD, CHANGED)                      \
    void EngineDX11::NAME(Command cmd) {                     \
        m_state->FIELD = static_cast<unsigned int>(cmd[1]);  \
        m_changes.states |= CHANGED;                         \
    }

SET_STATE(SetDepthTest, depth_test, CHANGED_DEPTH)
SET_STATE(SetDepthWrite, depth_write, CHANGED_DEPTH)
SET_STATE(SetDepthFunc, depth_func, CHANGED_DEPTH)
SET_STATE(SetAlphaTest, alpha_test, CHANGED_BLEND)

void EngineDX11::SetAlphaFunc(Command cmd) {
    m_state->alpha_func = static_cast<unsigned int>(cmd[1]);
    m_state->alpha_ref = static_cast<unsigned int>(cmd[2]);
    m_changes.states |= CHANGED_BLEND;
}

SET_STATE(SetStencilTest, stencil_test, CHANGED_STENCIL)

void EngineDX11::SetStencilFunc(Command cmd) {
    m_state->stencil_func = static_cast<unsigned int>(cmd[1]);
    m_state->stencil_ref = static_cast<unsigned int>(cmd[2]);
    m_state->stencil_func_mask = static_cast<unsigned int>(cmd[3]);
    m_changes.states |= CHANGED_STENCIL;
}

SET_STATE(SetStencilMask, stencil_mask, CHANGED_STENCIL)

void EngineDX11::SetStencilOp(Command cmd) {
    m_state->stencil_fail = static_cast<unsigned int>(cmd[1]);
    m_state->stencil_zfail = static_cast<unsigned int>(cmd[2]);
    m_state->stencil_pass = static_cast<unsigned int>(cmd[3]);
    m_changes.states |= CHANGED_STENCIL;
}

SET_STATE(SetFillMode, fill_mode, CHANGED_RASTERIZER)
SET_STATE(SetCullFace, cull_face, CHANGED_RASTERIZER)

void EngineDX11::SetDepthBias(Command cmd) {
    m_state->depth_bias = static_cast<unsigned int>(cmd[1]);
    m_state->slope_bias = static_cast<unsigned int>(cmd[2]);
    m_changes.states |= CHANGED_RASTERIZER;
}

void EngineDX11::SetBlendState(Command cmd) {
    m_state->blend[cmd[1]] = static_cast<unsigned int>(cmd[2]);
    m_changes.states |= CHANGED_BLEND;
}

void EngineDX11::SetSampler(Command cmd) {
    ShaderStage stage = reinterpret_cast<const CommandArg&>(cmd[1]).stage;
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    Sampler* sampler = argPointer<Sampler>(cmd[3]);
    ID3D11SamplerState* state = nullptr;
    if (sampler) {
        releaseResource(sampler);
        state = *static_cast<ID3D11SamplerState**>(sampler->GetPlatformResource());
    }
    m_state->samplers[stage][slot] = state;
    if (m_changes.samplers[stage] <= slot) m_changes.samplers[stage] = static_cast<unsigned char>(slot + 1);
}

SET_STATE(SetAlphaToCoverage, alpha_to_coverage, CHANGED_BLEND)

// Draws ------------------------------------------------------------------------

void EngineDX11::Draw(Command cmd) {
    ApplyDraw(0);
    m_changes.ClearDraw();
    D3D11_PRIMITIVE_TOPOLOGY type = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]);
    unsigned int start = static_cast<unsigned int>(cmd[4]);
    unsigned int count = vertexCount(type, static_cast<unsigned int>(cmd[2]));
    m_context.context->IASetPrimitiveTopology(type);
    m_context.context->Draw(count, start);
}

void EngineDX11::DrawInstancedIndirect(Command cmd) {
    ApplyDraw(0);
    m_changes.ClearDraw();
    D3D11_PRIMITIVE_TOPOLOGY type = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]);
    GenericBuffer* args = argPointer<GenericBuffer>(cmd[2]);
    if (args) {
        releaseResource(args);
        ID3D11Buffer* buffer = static_cast<GenericBufferViews*>(args->GetPlatformResource())->buffer;
        unsigned int offset = static_cast<unsigned int>(cmd[3]);
        m_context.context->IASetPrimitiveTopology(type);
        m_context.context->DrawInstancedIndirect(buffer, offset);
    }
}

void EngineDX11::DrawIndexed(Command cmd) {
    ApplyDraw(0);
    m_changes.ClearDraw();
    D3D11_PRIMITIVE_TOPOLOGY type = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]);
    unsigned int count = vertexCount(type, static_cast<unsigned int>(cmd[2]));
    int base_vertex = static_cast<int>(cmd[4]);
    unsigned int start = static_cast<unsigned int>(cmd[6]);
    m_context.context->IASetPrimitiveTopology(type);
    m_context.context->DrawIndexed(count, start, base_vertex);
}

void EngineDX11::DrawIndexedInstanced(Command cmd) {
    ApplyDraw(0);
    m_changes.ClearDraw();
    D3D11_PRIMITIVE_TOPOLOGY type = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]);
    unsigned int count = vertexCount(type, static_cast<unsigned int>(cmd[2]));
    int base_vertex = static_cast<int>(cmd[4]);
    unsigned int start = static_cast<unsigned int>(cmd[6]);
    unsigned int instances = static_cast<unsigned int>(cmd[3]);
    m_context.context->IASetPrimitiveTopology(type);
    m_context.context->DrawIndexedInstanced(count, instances, start, base_vertex, 0);
}

void EngineDX11::DrawIndexedInstancedIndirect(Command cmd) {
    ApplyDraw(0);
    m_changes.ClearDraw();
    D3D11_PRIMITIVE_TOPOLOGY type = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]);
    GenericBuffer* args = argPointer<GenericBuffer>(cmd[2]);
    if (args) {
        releaseResource(args);
        ID3D11Buffer* buffer = static_cast<GenericBufferViews*>(args->GetPlatformResource())->buffer;
        unsigned int offset = static_cast<unsigned int>(cmd[3]);
        m_context.context->IASetPrimitiveTopology(type);
        m_context.context->DrawIndexedInstancedIndirect(buffer, offset);
    }
}

void EngineDX11::DrawDirect(Command cmd) {
    unsigned int count = vertexCount(static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]), static_cast<unsigned int>(cmd[2]));
    unsigned int stride = static_cast<unsigned int>(cmd[4]);

    D3D11_BUFFER_DESC desc = {};
    desc.ByteWidth = stride * count;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    desc.StructureByteStride = stride;
    D3D11_SUBRESOURCE_DATA data;
    data.pSysMem = reinterpret_cast<const void*>(cmd[5]);
    data.SysMemPitch = 0;
    data.SysMemSlicePitch = 0;
    m_context.device->CreateBuffer(&desc, &data, &m_state->vertex_buffers[0]);
    m_temporaries.Add(m_state->vertex_buffers[0]);
    m_state->vertex_strides[0] = static_cast<unsigned int>(cmd[4]);
    m_state->vertex_offsets[0] = 0;

    ApplyDraw(1);
    m_changes.ClearDraw();
    m_context.context->IASetPrimitiveTopology(static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]));
    m_context.context->Draw(count, 0);
    m_state->vertex_buffers[0] = nullptr;
    m_bound->vertex_buffers[0] = nullptr;
}

void EngineDX11::DrawIndexedDirect(Command cmd) {
    unsigned int count = vertexCount(static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]), static_cast<unsigned int>(cmd[2]));
    unsigned int stride = static_cast<unsigned int>(cmd[4]);
    unsigned int vertices = static_cast<unsigned int>(cmd[5]);

    D3D11_BUFFER_DESC vertex_desc = {};
    vertex_desc.ByteWidth = stride * vertices;
    vertex_desc.Usage = D3D11_USAGE_IMMUTABLE;
    vertex_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertex_desc.StructureByteStride = stride;
    D3D11_SUBRESOURCE_DATA vertex_data;
    vertex_data.pSysMem = reinterpret_cast<const void*>(cmd[7]);
    vertex_data.SysMemPitch = 0;
    vertex_data.SysMemSlicePitch = 0;
    m_context.device->CreateBuffer(&vertex_desc, &vertex_data, &m_state->vertex_buffers[0]);
    m_temporaries.Add(m_state->vertex_buffers[0]);
    m_state->vertex_strides[0] = static_cast<unsigned int>(cmd[4]);
    m_state->vertex_offsets[0] = 0;

    D3D11_BUFFER_DESC index_desc = {};
    index_desc.ByteWidth = count * 2;
    index_desc.Usage = D3D11_USAGE_IMMUTABLE;
    index_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    index_desc.StructureByteStride = 2;
    D3D11_SUBRESOURCE_DATA index_data;
    index_data.pSysMem = reinterpret_cast<const void*>(cmd[6]);
    index_data.SysMemPitch = 0;
    index_data.SysMemSlicePitch = 0;
    m_context.device->CreateBuffer(&index_desc, &index_data, &m_state->index_buffer);
    m_temporaries.Add(m_state->index_buffer);
    m_state->index_format = DXGI_FORMAT_R16_UINT;

    ApplyDraw(1);
    m_changes.ClearDraw();
    m_context.context->IASetPrimitiveTopology(static_cast<D3D11_PRIMITIVE_TOPOLOGY>(cmd[1]));
    m_context.context->DrawIndexed(count, 0, 0);
    m_state->vertex_buffers[0] = nullptr;
    m_state->index_buffer = nullptr;
    m_bound->vertex_buffers[0] = nullptr;
    m_bound->index_buffer = nullptr;
}

void EngineDX11::Dispatch(Command cmd) {
    PrepareDispatch();
    ApplyChangedSamplers(5, STAGE_COUNT, 0x20);
    ApplyDispatch();
    m_changes.ClearDispatch();
    m_context.context->Dispatch(static_cast<unsigned int>(cmd[1]), static_cast<unsigned int>(cmd[2]),
                                static_cast<unsigned int>(cmd[3]));
}

void EngineDX11::DispatchIndirect(Command cmd) {
    PrepareDispatch();
    ApplyChangedSamplers(5, STAGE_COUNT, 0x20);
    ApplyDispatch();
    m_changes.ClearDispatch();
    GenericBuffer* args = argPointer<GenericBuffer>(cmd[1]);
    if (args) {
        releaseResource(args);
        ID3D11Buffer* buffer = static_cast<GenericBufferViews*>(args->GetPlatformResource())->buffer;
        m_context.context->DispatchIndirect(buffer, static_cast<unsigned int>(cmd[2]));
    }
}

// Buffers and shaders ------------------------------------------------------------

// The two halves of cmd[1] are the offset (high) and the stride (low); the
// parameters of DeviceBase::SetVertexBuffer have these names the other way round.
void EngineDX11::SetVertexBuffer(Command cmd) {
    VertexBuffer* buffer = argPointer<VertexBuffer>(cmd[3]);
    releaseResource(buffer);
    unsigned int offset = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int stride = static_cast<unsigned int>(cmd[1] & 0xffff);
    unsigned char slot = static_cast<unsigned char>(cmd[2]);
    m_state->vertex_buffers[slot] = static_cast<ID3D11Buffer*>(buffer->GetResource());
    m_state->vertex_offsets[slot] = offset;
    m_state->vertex_strides[slot] = stride;
    if (m_changes.vertex_buffers <= slot) m_changes.vertex_buffers = slot + 1;
}

void EngineDX11::SetIndexBuffer(Command cmd) {
    IndexBuffer* buffer = argPointer<IndexBuffer>(cmd[1]);
    releaseResource(buffer);
    m_state->index_buffer = static_cast<ID3D11Buffer*>(buffer->GetResource());
    m_state->index_format = kTextureFormatTable[static_cast<unsigned char>(buffer->m_desc->stride)];
}

void EngineDX11::SetInputLayout(Command cmd) {
    InputLayout* layout = argPointer<InputLayout>(cmd[1]);
    releaseResource(layout);
    m_state->input_layout = layout->GetResource();
}

void EngineDX11::SetVertexShader(Command cmd) {
    VertexShader* shader = argPointer<VertexShader>(cmd[1]);
    releaseResource(shader);
    m_state->vertex_shader = shader->GetResource();
}

}  // namespace GE
}  // namespace XG
