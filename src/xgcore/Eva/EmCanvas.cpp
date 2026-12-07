#include <d3d11.h>
#include "Eva/EmCanvas.h"

namespace XG {
namespace Eva {

enum EmResult : int {};

namespace {

enum {
    CMD_SET_RENDER_TARGET = 0x41,  // GUESS names, as in EmCanvasPortfolio
    CMD_SET_DEPTH_STENCIL = 0x42,
    CMD_SET_TEXTURE = 0x4a,
    CMD_SET_RW_TEXTURE = 0x4b,
};

inline unsigned long long* allocCommand(const EmDrawContext* context, unsigned __int64 qwords) {
    return context->m_ge_device_context.m_device.m_command_list->Allocate(qwords, 8);
}

inline void setTexture(const EmDrawContext* context, unsigned int id, GE::ShaderStage stage, unsigned int slot,
                       const void* view) {
    unsigned long long* cmd = allocCommand(context, 4);
    GE::CommandArg arg;
    arg.stage = stage;
    cmd[0] = (id << 16) | 4;
    reinterpret_cast<GE::CommandArg*>(cmd)[1] = arg;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(view);
}

template <class T>
inline T clampValue(T value, T low, T high) {
    return value < low ? low : (value > high ? high : value);
}

inline ID3D11Device* getDevice() { return GE::Engine::GetInstance()->GetContext()->device; }

// EmCanvasFormatId to DXGI_FORMAT for each kind of view (GUESS names).
const unsigned int s_srv_format[10] = {0x57, 0x29, 0x22, 0x36, 0x0a, 0x15, 0x29, 0x2e, 0x2e, 0x38};
const unsigned int s_target_format[10] = {0x57, 0x29, 0x22, 0x36, 0x0a, 0x14, 0x28, 0x2d, 0x2e, 0x37};
const unsigned int s_texture_format[10] = {0x57, 0x29, 0x22, 0x36, 0x0a, 0x13, 0x27, 0x2c, 0x2e, 0x35};
const unsigned int s_typeless_format[10] = {0x5a, 0x27, 0x21, 0x35, 0x09, 0x13, 0x27, 0x2c, 0x2e, 0x35};
// EmCanvasUsageId to D3D11_BIND_FLAG.
const unsigned int s_bind_flags[5] = {0x28, 0x20, 0x48, 0x40, 0xa8};
// EmMultiSampleType to sample count.
const unsigned int s_sample_count[5] = {1, 2, 4, 8, 16};

}  // namespace

EmCanvas::EmCanvas()
    : m_width(0),
      m_height(0),
      m_usage(0),
      m_format((EmCanvasFormatId)0),
      m_byte_size(0),
      m_size_mode(0),
      m_sample_type((EmMultiSampleType)0),
      m_sample_quality(0),
      m_no_resize(0) {}

EmCanvas::~EmCanvas() {}

void EmCanvas::SetDepthTexture(EmDrawContext* context, unsigned int slot) const {
    switch (m_usage) {
    case 0:
    case 2:
    case 4:
        setTexture(context, CMD_SET_TEXTURE, (GE::ShaderStage)4, slot, m_srv.Get());
        break;
    }
}

void* EmCanvas::GetTargetBuffer() {
    if (m_surface) return m_surface.Get();
    return m_depth_view.Get();
}

void EmCanvas::SetNoResize(int enable) { m_no_resize = enable; }

void EmCanvas::SetVertexTexture(EmDrawContext* context, unsigned int slot) const {
    switch (m_usage) {
    case 0:
    case 2:
    case 4:
        setTexture(context, CMD_SET_TEXTURE, (GE::ShaderStage)0, slot, m_srv.Get());
        break;
    }
}

void EmCanvas::SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const {
    switch (m_usage) {
    case 0:
    case 2:
    case 4:
        setTexture(context, CMD_SET_TEXTURE, stage, slot, m_srv.Get());
        break;
    }
}

void EmCanvas::SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const {
    if (m_usage == USAGE_RW_TEXTURE) setTexture(context, CMD_SET_RW_TEXTURE, stage, slot, m_rw_texture.Get());
}

void EmCanvas::SetRenderTarget(EmDrawContext* context, unsigned int index) const {
    switch (m_usage) {
    case 0:
    case 1:
    case 4: {
        const void* surface = m_surface.GetAddressOf();
        context->m_ge_device_context.m_render_target[index] = surface;
        unsigned long long* cmd = allocCommand(context, 3);
        cmd[0] = (CMD_SET_RENDER_TARGET << 16) | 3;
        cmd[1] = index;
        cmd[2] = reinterpret_cast<unsigned long long>(surface);
        break;
    }
    }
}

void EmCanvas::SetDepthStencil(EmDrawContext* context) const {
    if (m_usage == USAGE_DEPTH_STENCIL || m_usage == USAGE_DEPTH_TEXTURE) {
        unsigned long long* cmd = allocCommand(context, 2);
        cmd[0] = (CMD_SET_DEPTH_STENCIL << 16) | 2;
        cmd[1] = reinterpret_cast<unsigned long long>(m_surface.GetAddressOf());
    }
}

EmResult EmCanvas::Create(const EmCanvasDesc* desc) {
    GE::EngineLock lock;
    if (m_rw_texture) m_rw_texture = nullptr;
    if (m_srv) m_srv = nullptr;
    if (m_texture) m_texture = nullptr;
    if (m_depth_view) m_depth_view = nullptr;
    if (m_surface) m_surface = nullptr;
    if (m_target_texture) m_target_texture = nullptr;
    m_size_mode = desc->size_mode;
    if (desc->size_mode == 0) {
        m_width = desc->width;
        m_height = desc->height;
    } else {
        if (desc->size_mode == -1) {
            EmDraw* draw = EmDraw::GetInstance();
            m_width = draw->m_width;
            m_height = draw->m_height;
            EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
            m_width = (m_width * portfolio->m_screen_scale_x) >> 10;
            m_height = (portfolio->m_screen_scale_y * m_height) >> 10;
        } else {
            EmDraw* draw = EmDraw::GetInstance();
            m_width = draw->m_width;
            m_height = draw->m_height;
            m_width >>= m_size_mode - 1;
            m_height >>= m_size_mode - 1;
        }
    }
    m_width = clampValue(m_width, 1u, 0x2000u);
    m_height = clampValue(m_height, 1u, 0x2000u);

    EmResult result;
    switch (desc->usage) {
    case 0:
        result = createTextureAndSurface(m_width, m_height, (EmCanvasUsageId)0, desc->format, 0);
        break;
    case 1:
        result = createRenderTarget(m_width, m_height, (EmCanvasUsageId)1, desc->format, desc->sample_type,
                                    desc->sample_quality);
        break;
    case 2:
        result = createTextureAndSurface(m_width, m_height, (EmCanvasUsageId)2, desc->format, 0);
        break;
    case 3:
        result = createDepthStencilSurface(m_width, m_height, (EmCanvasUsageId)3, desc->format, desc->sample_type,
                                           desc->sample_quality);
        break;
    case 4:
        result = createTextureAndSurface(m_width, m_height, (EmCanvasUsageId)4, desc->format, desc->flags);
        break;
    default:
        return (EmResult)-3;
    }
    if (result == 0) {
        m_usage = desc->usage;
        m_format = desc->format;
        m_sample_type = desc->sample_type;
        m_sample_quality = desc->sample_quality;
    }
    return result;
}

EmResult EmCanvas::createTextureAndSurface(unsigned int width, unsigned int height, EmCanvasUsageId usage,
                                           EmCanvasFormatId format, unsigned int flags) {
    m_byte_size = 0;
    ID3D11Device* device = getDevice();
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = (DXGI_FORMAT)((flags & 1) ? s_typeless_format[format] : s_texture_format[format]);
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = s_bind_flags[usage];
    ComPtr<ID3D11Texture2D> texture;
    HRESULT hr = device->CreateTexture2D(&desc, 0, texture.ReleaseAndGetAddressOf());
    if (FAILED(hr)) {
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    if (desc.BindFlags & D3D11_BIND_RENDER_TARGET) {
        D3D11_RENDER_TARGET_VIEW_DESC rtv = {};
        rtv.Format = (DXGI_FORMAT)s_target_format[format];
        rtv.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        hr = device->CreateRenderTargetView(texture.Get(), &rtv, m_surface.ReleaseAndGetAddressOf());
    } else {
        D3D11_DEPTH_STENCIL_VIEW_DESC dsv = {};
        dsv.Format = (DXGI_FORMAT)s_target_format[format];
        dsv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        hr = device->CreateDepthStencilView(texture.Get(), &dsv, m_depth_view.ReleaseAndGetAddressOf());
    }
    if (FAILED(hr)) {
        texture.Reset();
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    D3D11_SHADER_RESOURCE_VIEW_DESC srv = {};
    srv.Format = (DXGI_FORMAT)s_srv_format[format];
    srv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srv.Texture2D.MipLevels = 1;
    hr = device->CreateShaderResourceView(texture.Get(), &srv, m_srv.ReleaseAndGetAddressOf());
    if (FAILED(hr)) {
        texture.Reset();
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    if (desc.BindFlags & D3D11_BIND_UNORDERED_ACCESS) {
        D3D11_UNORDERED_ACCESS_VIEW_DESC uav = {};
        uav.Format = (DXGI_FORMAT)s_srv_format[format];
        uav.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
        hr = device->CreateUnorderedAccessView(texture.Get(), &uav, m_rw_texture.ReleaseAndGetAddressOf());
        if (FAILED(hr)) {
            texture.Reset();
            m_byte_size = 0;
            return getErrorCode(hr);
        }
    }
    texture.As(&m_target_texture);
    texture.As(&m_texture);
    return (EmResult)0;
}

EmResult EmCanvas::createRenderTarget(unsigned int width, unsigned int height, EmCanvasUsageId usage,
                                      EmCanvasFormatId format, EmMultiSampleType sample_type,
                                      unsigned int sample_quality) {
    m_byte_size = 0;
    ID3D11Device* device = getDevice();
    UINT levels = 0;
    const unsigned int& count = s_sample_count[sample_type];
    const unsigned int& target_format = s_target_format[format];
    device->CheckMultisampleQualityLevels((DXGI_FORMAT)target_format, count, &levels);
    ComPtr<ID3D11Texture2D> texture;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = (DXGI_FORMAT)target_format;
    desc.SampleDesc.Count = count;
    desc.SampleDesc.Quality = sample_quality < levels ? sample_quality : levels;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = s_bind_flags[usage];
    HRESULT hr = device->CreateTexture2D(&desc, 0, texture.ReleaseAndGetAddressOf());
    if (FAILED(hr)) {
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    D3D11_RENDER_TARGET_VIEW_DESC rtv = {};
    rtv.Format = desc.Format;
    rtv.ViewDimension = desc.SampleDesc.Count > 1 ? D3D11_RTV_DIMENSION_TEXTURE2DMS : D3D11_RTV_DIMENSION_TEXTURE2D;
    hr = device->CreateRenderTargetView(texture.Get(), &rtv, m_surface.ReleaseAndGetAddressOf());
    if (FAILED(hr)) {
        texture.Reset();
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    texture.As(&m_target_texture);
    m_byte_size = count * height * width * 4;
    return (EmResult)0;
}

EmResult EmCanvas::createDepthStencilSurface(unsigned int width, unsigned int height, EmCanvasUsageId usage,
                                             EmCanvasFormatId format, EmMultiSampleType sample_type,
                                             unsigned int sample_quality) {
    m_srv.Reset();
    m_byte_size = 0;
    ID3D11Device* device = getDevice();
    UINT levels;
    const unsigned int& count = s_sample_count[sample_type];
    const unsigned int& target_format = s_target_format[format];
    device->CheckMultisampleQualityLevels((DXGI_FORMAT)target_format, count, &levels);
    ComPtr<ID3D11Texture2D> texture;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = (DXGI_FORMAT)target_format;
    desc.SampleDesc.Count = count;
    desc.SampleDesc.Quality = sample_quality < levels - 1 ? sample_quality : levels - 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = s_bind_flags[usage];
    HRESULT hr = device->CreateTexture2D(&desc, 0, texture.ReleaseAndGetAddressOf());
    if (FAILED(hr)) {
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    D3D11_DEPTH_STENCIL_VIEW_DESC dsv;
    dsv.Format = desc.Format;
    dsv.ViewDimension = desc.SampleDesc.Count > 1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
    dsv.Flags = 0;
    dsv.Texture2D.MipSlice = 0;
    hr = device->CreateDepthStencilView(texture.Get(), &dsv, m_depth_view.ReleaseAndGetAddressOf());
    if (FAILED(hr)) {
        texture.Reset();
        m_byte_size = 0;
        return getErrorCode(hr);
    }
    texture.As(&m_target_texture);
    m_byte_size = count * height * width * 4;
    return (EmResult)0;
}

EmResult EmCanvas::getErrorCode(long hr) {
    if (hr == DXGI_ERROR_INVALID_CALL) return (EmResult)-3;
    return hr == E_OUTOFMEMORY ? (EmResult)-6 : (EmResult)-1;
}

void EmCanvas::ReleaseDirect() {
    GE::EngineLock lock;
    if (m_rw_texture) m_rw_texture = nullptr;
    if (m_srv) m_srv = nullptr;
    if (m_texture) m_texture = nullptr;
    if (m_depth_view) m_depth_view = nullptr;
    if (m_surface) m_surface = nullptr;
    if (m_target_texture) m_target_texture = nullptr;
    m_byte_size = 0;
}

void EmCanvas::ResetDevice() {
    GE::EngineLock lock;
    if (m_no_resize || !m_size_mode) return;
    if (m_size_mode == -1) {
        EmDraw* draw = EmDraw::GetInstance();
        m_width = draw->m_width;
        m_height = draw->m_height;
        EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();
        unsigned int width = (portfolio->m_screen_scale_x * m_width) >> 10;
        unsigned int height = (portfolio->m_screen_scale_y * m_height) >> 10;
        m_width = width > 1 ? width : 1;
        m_height = height > 1 ? height : 1;
    } else {
        EmDraw* draw = EmDraw::GetInstance();
        m_width = draw->m_width;
        m_height = draw->m_height;
        m_width >>= m_size_mode - 1;
        m_height >>= m_size_mode - 1;
        m_width = clampValue(m_width, 1u, 0x2000u);
        m_height = clampValue(m_height, 1u, 0x2000u);
    }
    switch (m_usage) {
    case 0:
    case 2:
    case 4:
        createTextureAndSurface(m_width, m_height, (EmCanvasUsageId)m_usage, m_format, 0);
        break;
    case 1:
        createRenderTarget(m_width, m_height, (EmCanvasUsageId)m_usage, m_format, m_sample_type, m_sample_quality);
        break;
    case 3:
        createDepthStencilSurface(m_width, m_height, (EmCanvasUsageId)m_usage, m_format, m_sample_type,
                                  m_sample_quality);
        break;
    }
}

}  // namespace Eva
}  // namespace XG
