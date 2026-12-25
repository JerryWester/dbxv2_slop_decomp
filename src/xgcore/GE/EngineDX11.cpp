#include "GE/EngineDX11.h"
#include "GE/DrawUtil.h"
#include "GE/FrameImpl.h"
#include "GE/Heap.h"
#include "GE/ShaderUtil.h"
#include "XG/ComPtr.h"

namespace XG {
namespace GE {

// GUESS: names. The heaps that Initialize makes.
extern Heap* s_heap_0;  // dat_1805d2d78
extern Heap* s_heap_1;  // dat_1805d2d80

namespace {

template <class T>
inline void releaseAndClear(T*& object) {
    if (object) {
        object->Release();
        object = nullptr;
    }
}

template <class T>
inline void deleteAndClear(T*& object) {
    if (object) {
        delete object;
        object = nullptr;
    }
}

inline unsigned long long* newCommand(CmdUnit* unit, unsigned int id, unsigned int qwords) {
    unsigned long long* cmd = reserveCommand(unit, qwords, 8);
    cmd[0] = (id << 16) | qwords;
    return cmd;
}

inline unsigned long long stageArg(ShaderStage stage) {
    CommandArg arg;
    arg.stage = stage;
    return arg.u64;
}

}  // namespace

// Members of the recording device that the game expands here -----------------------------

inline DeviceBase::DeviceBase() : m_priority(nullptr), m_command_list(nullptr) {}

inline StaticCmdUnit::StaticCmdUnit()
    : m_stats(), m_cmd_buf(nullptr), m_tag_buf(nullptr), m_cmd_cur(nullptr), m_tag_cur(nullptr) {}

inline void DeviceBase::ApplySurface() { newCommand(m_command_list, 0x06, 1); }

inline void DeviceBase::SetDepthTest(int enable) {
    unsigned long long* cmd = newCommand(m_command_list, 0x10, 2);
    cmd[1] = enable;
}

inline void DeviceBase::SetDepthWrite(int enable) {
    unsigned long long* cmd = newCommand(m_command_list, 0x11, 2);
    cmd[1] = enable;
}

inline void DeviceBase::SetBlendState(unsigned int index, Blend blend) {
    unsigned long long* cmd = reserveCommand(m_command_list, 3, 8);
    cmd[0] = (0x1c << 16) | 3;
    cmd[1] = index;
    cmd[2] = blend.value;
}

inline void DeviceBase::SetVertexShaderConstantFloat(unsigned int reg, const float* data, unsigned int count) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned __int64 qwords = ((size + 7) >> 3) + 4;
    unsigned long long* cmd = reserveCommand(m_command_list, qwords, 16);
    if (count == 1) {
        cmd[0] = (0x32 << 16) | qwords;
        cmd[1] = reg;
    } else {
        cmd[0] = (0x2e << 16) | qwords;
        cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    }
    memcpy(&cmd[4], data, size);
}

inline void DeviceBase::SetPixelShaderConstantFloat(unsigned int reg, const float* data, unsigned int count) {
    unsigned __int64 size = static_cast<unsigned __int64>(count) * 16;
    unsigned __int64 qwords = ((size + 7) >> 3) + 4;
    unsigned long long* cmd = reserveCommand(m_command_list, qwords, 16);
    if (count == 1) {
        cmd[0] = (0x33 << 16) | qwords;
        cmd[1] = reg;
    } else {
        cmd[0] = (0x30 << 16) | qwords;
        cmd[1] = (reg << 16) | static_cast<unsigned long long>(count);
    }
    memcpy(&cmd[4], data, size);
}

inline void DeviceBase::SetTexture(ShaderStage stage, unsigned int slot, Texture2D* texture) {
    if (texture) texture->AddRef();
    unsigned long long* cmd = reserveCommand(m_command_list, 4, 8);
    cmd[0] = (0x38 << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(texture);
}

inline void DeviceBase::SetRawColorSurface(unsigned int index, const void* surface) {
    unsigned long long* cmd = reserveCommand(m_command_list, 3, 8);
    cmd[0] = (0x41 << 16) | 3;
    cmd[1] = index;
    cmd[2] = reinterpret_cast<unsigned long long>(surface);
}

inline void DeviceBase::SetRawDepthStencilSurface(const void* surface) {
    unsigned long long* cmd = reserveCommand(m_command_list, 2, 8);
    cmd[0] = (0x42 << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(surface);
}

inline void DeviceBase::SetRawSampler(ShaderStage stage, unsigned int slot, const void* sampler) {
    if (slot >= 16 || !sampler) return;
    unsigned long long* cmd = reserveCommand(m_command_list, 4, 8);
    cmd[0] = (0x43 << 16) | 4;
    cmd[1] = stageArg(stage);
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(sampler);
}

inline void ShaderUtil::SetScreen(Matrix4& out, unsigned int width, unsigned int height) {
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

// Buffers of the loose constants ----------------------------------------------------

ConstantSetDX11::~ConstantSetDX11() {}

DynamicBuffersDX11::DynamicBuffersDX11() : current(0) {
    for (int i = 0; i < 2; ++i) {
        memset(sets[i].constants[CONSTANTS_VERTEX], 0, sizeof(sets[i].constants[CONSTANTS_VERTEX]));
        memset(sets[i].constants[CONSTANTS_PIXEL], 0, sizeof(sets[i].constants[CONSTANTS_PIXEL]));
        sets[i].bools[CONSTANTS_PIXEL] = nullptr;
        sets[i].bools[CONSTANTS_VERTEX] = nullptr;
        memset(sets[i].bound[CONSTANTS_VERTEX], 0, sizeof(sets[i].bound[CONSTANTS_VERTEX]));
        memset(sets[i].bound[CONSTANTS_PIXEL], 0, sizeof(sets[i].bound[CONSTANTS_PIXEL]));
    }
}

void DynamicBuffersDX11::Create(ID3D11Device* device, const ConstantBlockDescDX11 (*blocks)[CONSTANT_BLOCK_COUNT]) {
    if (!device) return;
    D3D11_BUFFER_DESC desc = {0};
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    for (int i = 0; i < 2; ++i) {
        memset(sets[i].bound[CONSTANTS_VERTEX], 0, sizeof(sets[i].bound[CONSTANTS_VERTEX]));
        const ConstantBlockDescDX11* vertex_block = blocks[CONSTANTS_VERTEX];
        for (int j = 0; j < CONSTANT_BLOCK_COUNT; ++j, ++vertex_block) {
            desc.ByteWidth = vertex_block->size * sizeof(ShaderConstant);
            ID3D11Buffer*& buffer = sets[i].constants[CONSTANTS_VERTEX][j];
            if (desc.ByteWidth == 0) {
                buffer = nullptr;
            } else {
                device->CreateBuffer(&desc, nullptr, &buffer);
            }
            sets[i].bound[CONSTANTS_VERTEX][j] = buffer;
        }
        const ConstantBlockDescDX11* pixel_block = blocks[CONSTANTS_PIXEL];
        for (int j = 0; j < CONSTANT_BLOCK_COUNT; ++j, ++pixel_block) {
            desc.ByteWidth = pixel_block->size * sizeof(ShaderConstant);
            ID3D11Buffer*& buffer = sets[i].constants[CONSTANTS_PIXEL][j];
            if (desc.ByteWidth == 0) {
                buffer = nullptr;
            } else {
                device->CreateBuffer(&desc, nullptr, &buffer);
            }
            sets[i].bound[CONSTANTS_PIXEL][j] = buffer;
        }
        desc.ByteWidth = BOOL_CONSTANT_COUNT * sizeof(int);
        device->CreateBuffer(&desc, nullptr, &sets[i].bools[CONSTANTS_VERTEX]);
        sets[i].bound[CONSTANTS_VERTEX][CONSTANT_BLOCK_COUNT] = sets[i].bools[CONSTANTS_VERTEX];
        desc.ByteWidth = BOOL_CONSTANT_COUNT * sizeof(int);
        device->CreateBuffer(&desc, nullptr, &sets[i].bools[CONSTANTS_PIXEL]);
        sets[i].bound[CONSTANTS_PIXEL][CONSTANT_BLOCK_COUNT] = sets[i].bools[CONSTANTS_PIXEL];
    }
    ReleaseOld();
    current = 0;
}

void DynamicBuffersDX11::Release() {
    for (unsigned int i = 0; i < 2; ++i) {
        memset(sets[i].bound[CONSTANTS_PIXEL], 0, sizeof(sets[i].bound[CONSTANTS_PIXEL]));
        memset(sets[i].bound[CONSTANTS_VERTEX], 0, sizeof(sets[i].bound[CONSTANTS_VERTEX]));
        releaseAndClear(sets[i].bools[CONSTANTS_PIXEL]);
        releaseAndClear(sets[i].bools[CONSTANTS_VERTEX]);
        for (int j = 0; j < CONSTANT_BLOCK_COUNT; ++j) {
            if (sets[i].constants[CONSTANTS_PIXEL][j]) {
                sets[i].constants[CONSTANTS_PIXEL][j]->Release();
                sets[i].constants[CONSTANTS_PIXEL][j] = nullptr;
            }
        }
        for (int j = 0; j < CONSTANT_BLOCK_COUNT; ++j) {
            if (sets[i].constants[CONSTANTS_VERTEX][j]) {
                sets[i].constants[CONSTANTS_VERTEX][j]->Release();
                sets[i].constants[CONSTANTS_VERTEX][j] = nullptr;
            }
        }
        current = i;
        ReleaseOld();
    }
}

void DynamicBuffersDX11::ReleaseOld() {
    std::vector<ID3D11Buffer*>& released = sets[current].released;
    for (std::vector<ID3D11Buffer*>::iterator it = released.begin(); it != released.end(); ++it) {
        if (*it) (*it)->Release();
    }
    released.clear();
}

// What is bound ---------------------------------------------------------------------------

void StateDX11::Reset() {
    memset(&fill_mode, 0xab, offsetof(StateDX11, output));
    memset(&output, 0xab, sizeof(output));
    memset(&depth, 0xab, sizeof(depth));
    memset(&stencil, 0xab, sizeof(stencil));
    memset(samplers, 0xab, sizeof(samplers));
    memset(resources, 0, sizeof(resources) + sizeof(access));
    memset(access_counts, -1, sizeof(access_counts));
    memset(vertex_buffers, 0, sizeof(vertex_buffers) + sizeof(vertex_offsets) + sizeof(vertex_strides));
    index_buffer = nullptr;
    index_format = 0;
    input_layout = nullptr;
    vertex_shader = nullptr;
    pixel_shader = nullptr;
    compute_shader = nullptr;
    memset(color_surfaces, 0, sizeof(color_surfaces));
    depth_stencil_surface = nullptr;
    memset(targets, 0, sizeof(targets));
    depth_view = nullptr;
    memset(constants, 0, sizeof(constants) + sizeof(bools) + sizeof(constant_buffers));
    vertex_buffer_count = 0;
    rebind_resources = 0;
    rebind_access = 0;
    mode = 0;
}

// Caches of the state objects ---------------------------------------------------------

ObjectCachesDX11::ObjectCachesDX11() {}

void ObjectCachesDX11::Clear() {
    rasterizer.Clear();
    depth_stencil.Clear();
    blend.Clear();
    input_layout.Clear();
}

void ObjectCachesDX11::Swap() {
    input_layout.Swap();
    blend.Swap();
    depth_stencil.Swap();
    rasterizer.Swap();
}

// GPU time ------------------------------------------------------------------------------

GpuTimerDX11::GpuTimerDX11() : m_count(0), m_index(0) {
    for (int i = 0; i < MAX_FRAMES; ++i) {
        m_begin[i] = nullptr;
        m_end[i] = nullptr;
        m_disjoint[i] = nullptr;
    }
}

ErrorCode GpuTimerDX11::Create(ID3D11Device* device, unsigned int frames) {
    int ok = 1;
    ComPtr<ID3D11Query> begin;
    ComPtr<ID3D11Query> end;
    ComPtr<ID3D11Query> disjoint;
    D3D11_QUERY_DESC timestamp_desc = {D3D11_QUERY_TIMESTAMP, 0};
    D3D11_QUERY_DESC disjoint_desc = {D3D11_QUERY_TIMESTAMP_DISJOINT, 0};
    if (FAILED(device->CreateQuery(&timestamp_desc, begin.ReleaseAndGetAddressOf()))) ok = 0;
    if (FAILED(device->CreateQuery(&disjoint_desc, disjoint.ReleaseAndGetAddressOf()))) ok = 0;
    if (ok) {
        m_count = frames + 2 < MAX_FRAMES ? frames + 2 : MAX_FRAMES;
        for (unsigned int i = 0; i < m_count; ++i) {
            device->CreateQuery(&timestamp_desc, begin.ReleaseAndGetAddressOf());
            device->CreateQuery(&timestamp_desc, end.ReleaseAndGetAddressOf());
            device->CreateQuery(&disjoint_desc, disjoint.ReleaseAndGetAddressOf());
            m_begin[i] = begin.Detach();
            m_end[i] = end.Detach();
            m_disjoint[i] = disjoint.Detach();
        }
    }
    return ok ? kErrorCode_Success : kErrorCode_Error;
}

float GpuTimerDX11::Next(ID3D11DeviceContext* context) {
    if (m_count) m_index = (m_index + 1) % m_count;
    float seconds = 0.0f;
    if (m_begin[m_index] && m_end[m_index] && m_disjoint[m_index]) {
        UINT64 begin = 0;
        UINT64 end = 0;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjoint;
        HRESULT begin_result = context->GetData(m_begin[m_index], &begin, sizeof(begin), 0);
        HRESULT end_result = context->GetData(m_end[m_index], &end, sizeof(end), 0);
        HRESULT disjoint_result = context->GetData(m_disjoint[m_index], &disjoint, sizeof(disjoint), 0);
        if (SUCCEEDED(begin_result) && SUCCEEDED(end_result) && SUCCEEDED(disjoint_result)) {
            if (!disjoint.Disjoint) seconds = static_cast<float>(end - begin) / static_cast<float>(disjoint.Frequency);
        }
    }
    return seconds;
}

// The engine ----------------------------------------------------------------------------

EngineDX11::EngineDX11() : m_feature_level(D3D_FEATURE_LEVEL_9_1), m_last_sampler(nullptr), m_caches(nullptr) {
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        m_windows[i] = nullptr;
        m_swap_chains[i] = nullptr;
        m_window_textures[i] = nullptr;
        m_window_surfaces[i] = nullptr;
    }
    memset(&m_blocks, 0, sizeof(m_blocks));
}

void EngineDX11::SetWindow(unsigned int index, HWND window) { m_windows[index] = window; }

void EngineDX11::SetContext(ID3D11Device* device, ID3D11DeviceContext* context) {
    m_context.device = device;
    m_context.context = context;
    m_feature_level = device->GetFeatureLevel();
    vf37(m_base_context);
}

void EngineDX11::Finalize() {
    vf02();
    m_modes.clear();
    m_frame_pool.Release();
    m_command_pool.Finalize();
    deleteAndClear(s_heap_0);
    deleteAndClear(s_heap_1);
    if (!(m_flags & 2)) releaseAndClear(m_context.device);
    for (int i = 0; i < COMMAND_COUNT; ++i) {
        if (m_handlers[i]) {
            delete m_handlers[i];
            m_handlers[i] = nullptr;
        }
        if (m_drop_handlers[i]) {
            delete m_drop_handlers[i];
            m_drop_handlers[i] = nullptr;
        }
    }
}

ErrorCode EngineDX11::vf01() {
    ErrorCode error = resourceManager().Initialize();
    if (error != kErrorCode_Success) return error;
    vf34();
    error = CreateSwapChains();
    if (error != kErrorCode_Success) return error;
    error = vf35();
    if (error != kErrorCode_Success) {
        vf36();
        return error;
    }
    Engine::m_state = 1;
    vf37(m_base_context);
    return kErrorCode_Success;
}

void EngineDX11::vf02() {
    if (m_context.context) m_context.context->ClearState();
    vf36();
    ReleaseSwapChains();
    resourceManager().Finalize();
    if (!(m_flags & 2)) releaseAndClear(m_context.context);
    Engine::m_state = 0;
    vf37(m_base_context);
}

ErrorCode EngineDX11::Reset() {
    if (!m_context.device) return static_cast<ErrorCode>(0xfffcfffc);
    vf36();
    resourceManager().LostDevice();
    vf34();
    HRESULT result;
    for (unsigned int i = 0; i < m_display.window_mode; ++i) {
        result = m_swap_chains[i]->ResizeBuffers(m_swap_descs[i].BufferCount, m_display.windows[i].width, m_display.windows[i].height,
                                                 m_swap_descs[i].BufferDesc.Format, m_swap_descs[i].Flags);
        if (FAILED(result)) return static_cast<ErrorCode>(0xfffcfffe);
        if (!m_swap_descs[i].Windowed) m_swap_chains[0]->ResizeTarget(&m_swap_descs[i].BufferDesc);
        BOOL fullscreen;
        m_swap_chains[0]->GetFullscreenState(&fullscreen, nullptr);
        if (fullscreen == m_swap_descs[i].Windowed) {
            if (m_swap_descs[i].Windowed) {
                m_swap_chains[0]->SetFullscreenState(FALSE, nullptr);
            } else {
                IDXGIOutput* output = nullptr;
                m_swap_chains[0]->GetContainingOutput(&output);
                result = m_swap_chains[0]->SetFullscreenState(TRUE, output);
                DXGI_MODE_DESC mode = m_swap_descs[i].BufferDesc;
                memset(&mode.RefreshRate, 0, sizeof(mode.RefreshRate));
                m_swap_chains[0]->ResizeTarget(&mode);
            }
        }
    }
    if (vf35() != kErrorCode_Success) {
        vf36();
        return static_cast<ErrorCode>(0xfffcfffe);
    }
    if (resourceManager().ResetDevice() != kErrorCode_Success) return static_cast<ErrorCode>(0xfffcfffe);
    Engine::m_state = 3;
    vf37(m_base_context);
    return result == DXGI_ERROR_UNSUPPORTED ? kErrorCode_NotFound : kErrorCode_Success;
}

int EngineDX11::vf07() {
    for (unsigned int i = 0; i < m_display.window_mode; ++i) {
        if (!m_swap_chains[i]) return 1;
        HRESULT result = m_swap_chains[i]->Present(0, DXGI_PRESENT_TEST);
        if (result != S_OK && result != DXGI_STATUS_OCCLUDED) return 1;
    }
    return 0;
}

int EngineDX11::NeedsReset() {
    if (m_flags & 2) return 0;
    for (unsigned int i = 0; i < m_display.window_mode; ++i) {
        if (!m_swap_chains[i]) break;
        HRESULT result = m_swap_chains[i]->Present(0, DXGI_PRESENT_TEST);
        if (result == S_OK || result == DXGI_STATUS_OCCLUDED) {
            if (Engine::m_state >= 2) return 1;
        }
    }
    return 0;
}

RawSurface* EngineDX11::GetBackBuffer(unsigned int index) {
    return static_cast<RawSurface*>(m_window_surfaces[index]->GetResource());
}

RawSurface* EngineDX11::vf22(unsigned int index) { return &m_window_depths[index]; }

void EngineDX11::vf04() {
    vf40();
    vf41();
    const CommandRange* range = m_queue->vf04();
    if (m_context.context && Engine::m_state == 1) {
        m_context.context->ClearState();
        m_gpu_frame_time = m_timer.Next(m_context.context);
        {
            GpuTimerDX11& timer = m_timer;
            ID3D11DeviceContext* context = m_context.context;
            unsigned int index = timer.previous();
            if (timer.m_begin[index] && timer.m_disjoint[index]) {
                context->Begin(timer.m_disjoint[index]);
                context->End(timer.m_begin[index]);
            }
        }
        if (m_delay <= m_delay_limit) {
            m_caches->Clear();
            ExecuteCommands(*range);
            DrawLastPass(m_display);
            ExecuteCommands(reinterpret_cast<const CommandRange&>(m_last_commands));
            static_cast<CmdUnit&>(m_last_commands).Reset();
            m_caches->Swap();
        } else {
            DropCommands(*range);
        }
        ID3D11RenderTargetView* target = static_cast<ID3D11RenderTargetView*>(m_window_targets[0].unk00);
        m_context.context->OMSetRenderTargets(1, &target, nullptr);
        {
            GpuTimerDX11& timer = m_timer;
            ID3D11DeviceContext* context = m_context.context;
            unsigned int index = timer.previous();
            if (timer.m_end[index] && timer.m_disjoint[index]) {
                context->End(timer.m_end[index]);
                context->End(timer.m_disjoint[index]);
            }
        }
    } else {
        DropCommands(*range);
    }
}

int EngineDX11::vf05(float elapsed) {
    ++m_frame_index;
    if (m_frame_index >= m_frame_count) {
        m_frame_index = 0;
        resourceManager().Collect();
        if (Engine::m_state == 3) Engine::m_state = 1;
        if (m_sync_changed) m_sync_changed = 0;
        if (m_delay <= m_delay_limit) {
            for (unsigned int i = 0; i < m_display.window_mode; ++i) {
                if (m_swap_chains[i] && FAILED(m_swap_chains[i]->Present(m_sync_interval, 0))) return 1;
            }
        }
        SyncFrame(elapsed);
        vf37(m_base_context);
        return 0;
    }
    if (m_display.unk10) WaitRefresh();
    return 0;
}

ErrorCode EngineDX11::vf34() {
    if (!(m_flags & 2)) {
        for (unsigned int i = 0; i < m_display.window_mode; ++i) {
            DXGI_SWAP_CHAIN_DESC& desc = m_swap_descs[i];
            memset(&desc, 0, sizeof(desc));
            desc.OutputWindow = m_windows[i];
            desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
            desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            desc.BufferCount = 2;
            desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
            DXGI_MODE_DESC& mode = desc.BufferDesc;
            if (m_display.fullscreen == 1) {
                desc.Windowed = FALSE;
                mode.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                mode.Width = m_display.windows[i].width;
                mode.Height = m_display.windows[i].height;
                mode.RefreshRate.Numerator = m_display.windows[i].refresh_numerator;
                mode.RefreshRate.Denominator = m_display.windows[i].refresh_denominator;
            } else {
                desc.Windowed = TRUE;
                mode.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                mode.Width = m_display.windows[i].width;
                mode.Height = m_display.windows[i].height;
                mode.RefreshRate.Numerator = 0;
                mode.RefreshRate.Denominator = 0;
            }
            mode.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
            mode.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
            // The game asks for the samples and then does the same for every number.
            if (m_display.multisample_count == 1) {
                desc.SampleDesc.Count = 1;
                desc.SampleDesc.Quality = 0;
            } else {
                desc.SampleDesc.Count = 1;
                desc.SampleDesc.Quality = 0;
            }
        }
    }
    return kErrorCode_Success;
}

ErrorCode EngineDX11::CreateSwapChains() {
    if (m_swap_chains[0]) return kErrorCode_Success;
    if (m_flags & 2) return kErrorCode_Success;
    ErrorCode error = kErrorCode_InvalidName;
    ComPtr<IDXGIDevice> device;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory> factory;
    if (SUCCEEDED(m_context.device->QueryInterface(__uuidof(IDXGIDevice),
                                                   reinterpret_cast<void**>(device.ReleaseAndGetAddressOf()))) &&
        SUCCEEDED(device->GetAdapter(adapter.ReleaseAndGetAddressOf())) &&
        SUCCEEDED(adapter->GetParent(__uuidof(IDXGIFactory),
                                     reinterpret_cast<void**>(factory.ReleaseAndGetAddressOf())))) {
        factory->MakeWindowAssociation(m_windows[0], DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
        for (unsigned int i = 0; i < m_display.window_mode; ++i) {
            factory->CreateSwapChain(m_context.device, &m_swap_descs[i], &m_swap_chains[i]);
            factory->MakeWindowAssociation(m_swap_descs[i].OutputWindow, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
        }
        error = kErrorCode_Success;
    }
    device.Reset();
    adapter.Reset();
    factory.Reset();
    return error;
}

void EngineDX11::ReleaseSwapChains() {
    if (m_flags & 2) return;
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        if (m_swap_chains[i]) {
            m_swap_chains[i]->SetFullscreenState(FALSE, nullptr);
            m_swap_chains[i]->Release();
            m_swap_chains[i] = nullptr;
        }
    }
}

void EngineDX11::vf37(DisplayContext& context) {
    context.device = m_context.device;
    context.context = m_context.context;
    context.feature_level = m_feature_level;
    for (int i = 0; i < WINDOW_COUNT; ++i) {
        context.swap_chains[i] = m_swap_chains[i];
        if (m_window_surfaces[i]) {
            context.back_buffers[i] = m_window_surfaces[i]->GetResource();
        } else {
            context.back_buffers[i] = nullptr;
        }
        context.depth_surfaces[i] = &m_window_depths[i];
    }
}

// Shader model, texture size and number of displays.
ErrorCode EngineDX11::vf38(const EngineCreateDesc& desc) {
    memset(&m_desc, 0, sizeof(m_desc));
    m_desc.unk00 = desc.unk04;
    m_desc.unk4c = 1;
    m_desc.depth_texture = 0;
    m_desc.unk24 = 1;
    switch (static_cast<unsigned int>(m_context.device->GetFeatureLevel())) {
    case D3D_FEATURE_LEVEL_9_1:
    case D3D_FEATURE_LEVEL_9_2:
        m_desc.pixel_shader_major = 3;
        m_desc.pixel_shader_minor = 0;
        m_desc.vertex_shader_major = 3;
        m_desc.vertex_shader_minor = 0;
        m_desc.max_texture_height = 2048;
        m_desc.max_texture_width = 2048;
        break;
    case D3D_FEATURE_LEVEL_9_3:
        m_desc.pixel_shader_major = 3;
        m_desc.pixel_shader_minor = 0;
        m_desc.vertex_shader_major = 3;
        m_desc.vertex_shader_minor = 0;
        m_desc.max_texture_height = 4096;
        m_desc.max_texture_width = 4096;
        break;
    case D3D_FEATURE_LEVEL_10_0:
        m_desc.pixel_shader_major = 4;
        m_desc.pixel_shader_minor = 0;
        m_desc.vertex_shader_major = 4;
        m_desc.vertex_shader_minor = 0;
        m_desc.max_texture_height = 8192;
        m_desc.max_texture_width = 8192;
        break;
    case D3D_FEATURE_LEVEL_10_1:
        m_desc.pixel_shader_major = 4;
        m_desc.vertex_shader_major = 4;
        m_desc.pixel_shader_minor = 1;
        m_desc.vertex_shader_minor = 1;
        m_desc.max_texture_height = 8192;
        m_desc.max_texture_width = 8192;
        break;
    case D3D_FEATURE_LEVEL_11_0:
        m_desc.pixel_shader_major = 5;
        m_desc.pixel_shader_minor = 0;
        m_desc.vertex_shader_major = 5;
        m_desc.vertex_shader_minor = 0;
        m_desc.max_texture_height = 16384;
        m_desc.max_texture_width = 16384;
        break;
    }
    ComPtr<IDXGIDevice> device;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIOutput> output;
    if (SUCCEEDED(m_context.device->QueryInterface(__uuidof(IDXGIDevice),
                                                   reinterpret_cast<void**>(device.ReleaseAndGetAddressOf()))) &&
        SUCCEEDED(device->GetAdapter(adapter.ReleaseAndGetAddressOf()))) {
        unsigned int count = 0;
        while (adapter->EnumOutputs(count, output.ReleaseAndGetAddressOf()) == S_OK) ++count;
        m_desc.output_count = count;
    }
    output.Reset();
    adapter.Reset();
    device.Reset();
    return kErrorCode_Success;
}

void EngineDX11::vf39(Afx::DisplayDesc& desc) {
    if (desc.windows[0].width == 0) desc.windows[0].width = 1;
    if (desc.windows[0].height == 0) desc.windows[0].height = 1;
    if (desc.fullscreen) {
        vf17(desc.windows[0], desc.windows[0].width, desc.windows[0].height, desc.windows[0].refresh_numerator,
             desc.windows[0].refresh_denominator);
    } else {
        desc.windows[0].refresh_numerator = m_mode.refresh_numerator;
        desc.windows[0].refresh_denominator = m_mode.refresh_denominator;
    }
}

void EngineDX11::vf40() {
    static StateDX11 defaults;
    *m_state = defaults;
    m_dynamic.current = 1 - m_dynamic.current;
    m_dynamic.ReleaseOld();
}

void EngineDX11::vf41() {
    m_bound->Reset();
    m_changes.SetAll();
}

void EngineDX11::vf42() {
    PrepareDraw();
    FlushChanges(m_state->mode);
}

// Copies the frame to the windows with the gamma of the display settings.
void EngineDX11::DrawLastPass(const Afx::DisplayDesc& desc) {
    DeviceWin32Dx11& device = m_device;
    if (device.Begin(0xffffffff) != kErrorCode_Success) return;
    device.SetDepthTest(0);
    device.SetDepthWrite(0);
    Blend blend = {0x01220122};
    device.SetBlendState(0, blend);
    device.SetRawSampler(argStage(STAGE_PIXEL_DX11), 0, m_last_sampler);
    __m128 gamma = _mm_setr_ps(desc.gamma, desc.gamma, desc.gamma, 1.0f);
    device.SetPixelShaderConstantFloat(0, reinterpret_cast<const float*>(&gamma), 1);
    ShaderUtil::SetShader(device, 7);
    __m128 uv = _mm_setr_ps(0.0f, 0.0f, 1.0f, 1.0f);
    for (unsigned int i = 0; i < desc.window_mode; ++i) {
        unsigned int width = desc.windows[i].width;
        unsigned int height = desc.windows[i].height;
        device.SetRawColorSurface(0, &m_window_targets[i]);
        device.SetRawDepthStencilSurface(&m_window_depths[i]);
        device.ApplySurface();
        Matrix4 screen;
        ShaderUtil::SetScreen(screen, width, height);
        device.SetVertexShaderConstantFloat(0, &screen.m[0][0], 4);
        device.SetTexture(argStage(STAGE_PIXEL_DX11), 0, m_window_textures[i]);
        Color color;
        color.r = 0;
        color.g = 0;
        color.b = 0;
        color.a = 0xff;
        __m128 rect = _mm_setr_ps(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
        DrawUtil::DrawDecalRect2D(device, reinterpret_cast<const Vector4&>(rect), reinterpret_cast<const Vector4&>(uv),
                                  color, 0.0f);
    }
    device.End();
}

}  // namespace GE
}  // namespace XG
