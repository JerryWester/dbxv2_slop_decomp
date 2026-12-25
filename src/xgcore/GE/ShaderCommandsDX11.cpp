#include "GE/EngineDX11.h"

namespace XG {
namespace GE {

template <class T>
inline void markSlot(T& end, unsigned int slot) {
    if (end <= slot) end = static_cast<T>(slot + 1);
}

// Shaders ------------------------------------------------------------------------

void EngineDX11::SetPixelShader(Command cmd) {
    PixelShader* shader = argPointer<PixelShader>(cmd[1]);
    releaseResource(shader);
    m_state->pixel_shader = static_cast<ShaderObjectDX11*>(shader->GetResource());
}

void EngineDX11::SetComputeShader(Command cmd) {
    ComputeShader* shader = argPointer<ComputeShader>(cmd[1]);
    releaseResource(shader);
    m_state->compute_shader = static_cast<ShaderObjectDX11*>(shader->GetResource());
}

// Constants ----------------------------------------------------------------------

// Loose constants. The registers begin at the high half of the first argument,
// the low half is their number.
void EngineDX11::SetVSConstantFloat(Command cmd) {
    unsigned int begin = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int count = static_cast<unsigned int>(cmd[1] & 0xffff);
    memcpy(&m_state->constants[CONSTANTS_VERTEX][begin], &cmd[4], count * sizeof(ShaderConstant));
    unsigned int end = begin + count;
    unsigned int last = m_blocks.block[CONSTANTS_VERTEX][end - 1];
    for (unsigned int block = m_blocks.block[CONSTANTS_VERTEX][begin]; block <= last; ++block) {
        m_changes.constants[CONSTANTS_VERTEX].set(block);
        unsigned int size = m_blocks.size[CONSTANTS_VERTEX][block];
        unsigned int used = end - m_blocks.first[CONSTANTS_VERTEX][block];
        if (used < size) size = used;
        if (m_changes.constant_ends[CONSTANTS_VERTEX][block] < size)
            m_changes.constant_ends[CONSTANTS_VERTEX][block] = static_cast<unsigned short>(size);
    }
}

void EngineDX11::SetVSConstantFloat1(Command cmd) {
    unsigned int index = static_cast<unsigned int>(cmd[1]);
    _mm_storeu_ps(m_state->constants[CONSTANTS_VERTEX][index].value, _mm_loadu_ps(reinterpret_cast<const float*>(&cmd[4])));
    unsigned int end = index + 1;
    unsigned int block = m_blocks.block[CONSTANTS_VERTEX][index];
    m_changes.constants[CONSTANTS_VERTEX].set(block);
    unsigned int used = end - m_blocks.first[CONSTANTS_VERTEX][block];
    if (m_changes.constant_ends[CONSTANTS_VERTEX][block] < used)
        m_changes.constant_ends[CONSTANTS_VERTEX][block] = static_cast<unsigned short>(used);
}

void EngineDX11::SetVSConstantFloatPointer(Command cmd) {
    unsigned int begin = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int count = static_cast<unsigned int>(cmd[1] & 0xffff);
    memcpy(&m_state->constants[CONSTANTS_VERTEX][begin], reinterpret_cast<const void*>(cmd[2]), count * sizeof(ShaderConstant));
    unsigned int end = begin + count;
    unsigned int last = m_blocks.block[CONSTANTS_VERTEX][end - 1];
    for (unsigned int block = m_blocks.block[CONSTANTS_VERTEX][begin]; block <= last; ++block) {
        m_changes.constants[CONSTANTS_VERTEX].set(block);
        unsigned int size = m_blocks.size[CONSTANTS_VERTEX][block];
        unsigned int used = end - m_blocks.first[CONSTANTS_VERTEX][block];
        if (used < size) size = used;
        if (m_changes.constant_ends[CONSTANTS_VERTEX][block] < size)
            m_changes.constant_ends[CONSTANTS_VERTEX][block] = static_cast<unsigned short>(size);
    }
}

void EngineDX11::SetVSConstantBool(Command cmd) {
    unsigned int begin = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int count = static_cast<unsigned int>(cmd[1] & 0xffff);
    memcpy(&m_state->bools[CONSTANTS_VERTEX][begin], &cmd[3], count * sizeof(unsigned int));
    unsigned short changed = m_changes.bools[CONSTANTS_VERTEX];
    m_changes.vertex_bools = 1;
    if (changed < begin + count) m_changes.bools[CONSTANTS_VERTEX] = static_cast<unsigned short>(begin + count);
}

void EngineDX11::SetPSConstantFloat(Command cmd) {
    unsigned int begin = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int count = static_cast<unsigned int>(cmd[1] & 0xffff);
    memcpy(&m_state->constants[CONSTANTS_PIXEL][begin], &cmd[4], count * sizeof(ShaderConstant));
    unsigned int end = begin + count;
    unsigned int last = m_blocks.block[CONSTANTS_PIXEL][end - 1];
    for (unsigned int block = m_blocks.block[CONSTANTS_PIXEL][begin]; block <= last; ++block) {
        m_changes.constants[CONSTANTS_PIXEL].set(block);
        unsigned int size = m_blocks.size[CONSTANTS_PIXEL][block];
        unsigned int used = end - m_blocks.first[CONSTANTS_PIXEL][block];
        if (used < size) size = used;
        if (m_changes.constant_ends[CONSTANTS_PIXEL][block] < size)
            m_changes.constant_ends[CONSTANTS_PIXEL][block] = static_cast<unsigned short>(size);
    }
}

void EngineDX11::SetPSConstantFloat1(Command cmd) {
    unsigned int index = static_cast<unsigned int>(cmd[1]);
    _mm_storeu_ps(m_state->constants[CONSTANTS_PIXEL][index].value, _mm_loadu_ps(reinterpret_cast<const float*>(&cmd[4])));
    unsigned int end = index + 1;
    unsigned int block = m_blocks.block[CONSTANTS_PIXEL][index];
    m_changes.constants[CONSTANTS_PIXEL].set(block);
    unsigned int used = end - m_blocks.first[CONSTANTS_PIXEL][block];
    if (m_changes.constant_ends[CONSTANTS_PIXEL][block] < used)
        m_changes.constant_ends[CONSTANTS_PIXEL][block] = static_cast<unsigned short>(used);
}

void EngineDX11::SetPSConstantFloatPointer(Command cmd) {
    unsigned int begin = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int count = static_cast<unsigned int>(cmd[1] & 0xffff);
    memcpy(&m_state->constants[CONSTANTS_PIXEL][begin], reinterpret_cast<const void*>(cmd[2]), count * sizeof(ShaderConstant));
    unsigned int end = begin + count;
    unsigned int last = m_blocks.block[CONSTANTS_PIXEL][end - 1];
    for (unsigned int block = m_blocks.block[CONSTANTS_PIXEL][begin]; block <= last; ++block) {
        m_changes.constants[CONSTANTS_PIXEL].set(block);
        unsigned int size = m_blocks.size[CONSTANTS_PIXEL][block];
        unsigned int used = end - m_blocks.first[CONSTANTS_PIXEL][block];
        if (used < size) size = used;
        if (m_changes.constant_ends[CONSTANTS_PIXEL][block] < size)
            m_changes.constant_ends[CONSTANTS_PIXEL][block] = static_cast<unsigned short>(size);
    }
}

void EngineDX11::SetPSConstantBool(Command cmd) {
    unsigned int begin = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int count = static_cast<unsigned int>(cmd[1] & 0xffff);
    memcpy(&m_state->bools[CONSTANTS_PIXEL][begin], &cmd[3], count * sizeof(unsigned int));
    unsigned short changed = m_changes.bools[CONSTANTS_PIXEL];
    m_changes.pixel_bools = 1;
    if (changed < begin + count) m_changes.bools[CONSTANTS_PIXEL] = static_cast<unsigned short>(begin + count);
}

// Buffers and textures of a stage --------------------------------------------------

void EngineDX11::SetConstantBuffer(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    ConstantBuffer* buffer = argPointer<ConstantBuffer>(cmd[3]);
    ID3D11Buffer* platform = nullptr;
    if (buffer) {
        releaseResource(buffer);
        platform = *static_cast<ID3D11Buffer**>(buffer->GetPlatformResource());
    }
    m_state->constant_buffers[stage][slot] = platform;
    markSlot(m_changes.constant_buffers[stage], slot);
}

void EngineDX11::SetConstantBufferRawData(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    D3D11_SUBRESOURCE_DATA data = {reinterpret_cast<const void*>(cmd[3])};
    if (data.pSysMem) {
        D3D11_BUFFER_DESC desc = {};
        desc.ByteWidth = static_cast<unsigned int>(cmd[4]);
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        if (SUCCEEDED(m_context.device->CreateBuffer(&desc, &data, &m_state->constant_buffers[stage][slot])))
            m_dynamic.Add(m_state->constant_buffers[stage][slot]);
        markSlot(m_changes.constant_buffers[stage], slot);
    }
}

void EngineDX11::SetTexture(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    Texture2D* texture = argPointer<Texture2D>(cmd[3]);
    void* view = nullptr;
    if (texture) {
        releaseResource(texture);
        view = texture->GetResource();
    }
    m_state->resources[stage][slot] = static_cast<ID3D11ShaderResourceView*>(view);
    markSlot(m_changes.resources[stage], slot);
}

void EngineDX11::SetRWTexture(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    Texture2D* texture = argPointer<Texture2D>(cmd[3]);
    ID3D11UnorderedAccessView* view = nullptr;
    if (texture) {
        releaseResource(texture);
        view = static_cast<ID3D11UnorderedAccessView*>(
            static_cast<PlatformResource*>(texture->GetPlatformResource())->unk10);
    }
    unsigned __int64 index = static_cast<__int64>(stage) * ACCESS_COUNT + slot;
    m_state->access[index] = view;
    m_state->access_counts[index] = 0xffffffff;
    markSlot(m_changes.access[stage], slot);
}

void EngineDX11::SetGenericBuffer(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    GenericBufferType type = reinterpret_cast<const CommandArg&>(cmd[3]).buffer_type;
    GenericBuffer* buffer = argPointer<GenericBuffer>(cmd[4]);
    ID3D11ShaderResourceView* view = nullptr;
    if (buffer) {
        releaseResource(buffer);
        GenericBufferViews* views = static_cast<GenericBufferViews*>(buffer->GetPlatformResource());
        switch (static_cast<int>(type)) {
        case 0: view = views->views[0].resource; break;
        case 1: view = views->views[1].resource; break;
        case 2: view = views->views[2].resource; break;
        }
    }
    m_state->resources[stage][slot] = view;
    markSlot(m_changes.resources[stage], slot);
}

void EngineDX11::SetRWGenericBuffer(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    GenericBufferType type = reinterpret_cast<const CommandArg&>(cmd[3]).buffer_type;
    GenericBuffer* buffer = argPointer<GenericBuffer>(cmd[4]);
    ID3D11UnorderedAccessView* view = nullptr;
    unsigned int initial_count = 0xffffffff;
    if (buffer) {
        releaseResource(buffer);
        GenericBufferViews* views = static_cast<GenericBufferViews*>(buffer->GetPlatformResource());
        switch (static_cast<int>(type)) {
        case 0: view = views->views[0].access; break;
        case 1: view = views->views[1].access; break;
        case 2: view = views->views[2].access; break;
        }
        initial_count = static_cast<unsigned int>(cmd[5]);
    }
    unsigned __int64 index = static_cast<__int64>(stage) * ACCESS_COUNT + slot;
    m_state->access[index] = view;
    m_state->access_counts[index] = initial_count;
    markSlot(m_changes.access[stage], slot);
}

// Raw objects, which carry no reference ----------------------------------------------

void EngineDX11::SetRawColorSurface(Command cmd) {
    if (cmd[1] < COLOR_SURFACE_COUNT) m_state->color_surfaces[cmd[1]] = reinterpret_cast<SurfaceViews*>(cmd[2]);
}

void EngineDX11::SetRawDepthStencilSurface(Command cmd) {
    m_state->depth_stencil_surface = reinterpret_cast<SurfaceViews*>(cmd[1]);
}

void EngineDX11::SetRawSampler(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    m_state->samplers[stage][slot] = reinterpret_cast<ID3D11SamplerState*>(cmd[3]);
    markSlot(m_changes.samplers[stage], slot);
}

void EngineDX11::SetRawVertexBuffer(Command cmd) {
    unsigned int offset = static_cast<unsigned int>(cmd[1] >> 16);
    unsigned int stride = static_cast<unsigned int>(cmd[1] & 0xffff);
    unsigned char slot = static_cast<unsigned char>(cmd[2]);
    m_state->vertex_buffers[slot] = reinterpret_cast<ID3D11Buffer*>(cmd[3]);
    m_state->vertex_offsets[slot] = offset;
    m_state->vertex_strides[slot] = stride;
    if (m_changes.vertex_buffers <= slot) m_changes.vertex_buffers = slot + 1;
}

void EngineDX11::SetRawIndexBuffer(Command cmd) {
    m_state->index_buffer = reinterpret_cast<ID3D11Buffer*>(cmd[1]);
    m_state->index_format = kTextureFormatTable[static_cast<unsigned char>(cmd[2])];
}

void EngineDX11::SetRawInputLayout(Command cmd) { m_state->input_layout = reinterpret_cast<void*>(cmd[1]); }

void EngineDX11::SetRawVertexShader(Command cmd) { m_state->vertex_shader = reinterpret_cast<ShaderObjectDX11*>(cmd[1]); }

void EngineDX11::SetRawPixelShader(Command cmd) { m_state->pixel_shader = reinterpret_cast<ShaderObjectDX11*>(cmd[1]); }

void EngineDX11::SetRawConstantBuffer(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    m_state->constant_buffers[stage][slot] = reinterpret_cast<ID3D11Buffer*>(cmd[3]);
    markSlot(m_changes.constant_buffers[stage], slot);
}

void EngineDX11::SetRawTexture(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    m_state->resources[stage][slot] = reinterpret_cast<ID3D11ShaderResourceView*>(cmd[3]);
    markSlot(m_changes.resources[stage], slot);
}

void EngineDX11::SetRawRWTexture(Command cmd) {
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    ShaderStage stage = argStage(cmd[1]);
    unsigned __int64 index = static_cast<__int64>(stage) * ACCESS_COUNT + slot;
    m_state->access[index] = reinterpret_cast<ID3D11UnorderedAccessView*>(cmd[3]);
    m_state->access_counts[index] = 0xffffffff;
    markSlot(m_changes.access[stage], slot);
}

void EngineDX11::SetRawGenericBuffer(Command cmd) {
    ShaderStage stage = argStage(cmd[1]);
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    m_state->resources[stage][slot] = reinterpret_cast<ID3D11ShaderResourceView*>(cmd[4]);
    markSlot(m_changes.resources[stage], slot);
}

void EngineDX11::SetRawRWGenericBuffer(Command cmd) {
    unsigned int slot = static_cast<unsigned int>(cmd[2]);
    ShaderStage stage = argStage(cmd[1]);
    unsigned __int64 index = static_cast<__int64>(stage) * ACCESS_COUNT + slot;
    m_state->access[index] = reinterpret_cast<ID3D11UnorderedAccessView*>(cmd[4]);
    m_state->access_counts[index] = static_cast<unsigned int>(cmd[5]);
    markSlot(m_changes.access[stage], slot);
}

}  // namespace GE
}  // namespace XG
