#include <d3d11.h>
#include "Afx/IFramework.h"
#include "GE/Device.h"
#include "GE/Resource.h"
#include "XG/ComPtr.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

// Same layout as RawSurface in CaptureUtil.h. A surface has one of the views.
struct PlatformSurface {
    ComPtr<ID3D11RenderTargetView> render_target;  // 0x00
    ComPtr<ID3D11DepthStencilView> depth_stencil;  // 0x08
    ComPtr<ID3D11Texture2D> texture;               // 0x10
};
static_assert(sizeof(PlatformSurface) == 0x18, "PlatformSurface size");

void DestroyPlatformSurface(PlatformSurface* surface);  // sub_180102e60
ErrorCode CreatePlatformSurface(const SurfaceCreationDesc& desc, PlatformSurface** out);  // sub_1801026b0
extern const unsigned int kTextureFormatTable[];  // dat_18033ff90, DXGI formats

struct SurfaceImpl {
    SurfaceImpl() : platform(nullptr), owner(nullptr), mip_level(0), array_slice(0) {
        desc.width = 0;
        desc.height = 0;
        desc.screen_scale = 0.0f;
        desc.msaa.count = 1;
        desc.msaa.quality = 0;
    }

    SurfaceCreationDesc desc;   // 0x00..0x1b
    PlatformSurface* platform;  // 0x20
    Resource* owner;            // 0x28
    int mip_level;              // 0x30
    int array_slice;            // 0x34
};

static_assert(sizeof(SurfaceCreationDesc) == 0x1c, "SurfaceCreationDesc size");
static_assert(sizeof(SurfaceImpl) == 0x38, "SurfaceImpl size");
static_assert(sizeof(Surface) == 0x30, "Surface size");

Surface::Surface() : Resource(3) {
    m_impl = XG_NEW_ALIGNED(16) SurfaceImpl();
}

Surface::~Surface() {
    if (m_impl) {
        delete m_impl;
    }
}

ErrorCode Surface::Create(const SurfaceCreationDesc& desc) {
    m_impl->platform = nullptr;
    m_impl->owner = nullptr;
    m_impl->mip_level = 0;
    m_impl->array_slice = 0;

    SurfaceCreationDesc local_desc = desc;
    if (desc.screen_scale > 0.0f) {
        Engine* engine = Engine::s_instance;
        unsigned int w = engine->GetDisplayDesc()->windows[0].width;
        unsigned int h = engine->GetDisplayDesc()->windows[0].height;
        local_desc.msaa = *reinterpret_cast<const SampleDesc*>(&engine->GetDisplayDesc()->multisample_count);
        local_desc.width = static_cast<unsigned int>(static_cast<float>(w) * desc.screen_scale);
        local_desc.height = static_cast<unsigned int>(static_cast<float>(h) * desc.screen_scale);
    }

    ErrorCode err = CreatePlatformSurface(local_desc, &m_impl->platform);
    if (err == kErrorCode_Success) {
        m_impl->desc = local_desc;
    }
    return err;
}

// Makes the view of a texture that was created as a render target or a depth
// buffer. The views always use mip level 0 and no array slice; the parameters
// are only stored.
ErrorCode Surface::Create(Resource* resource, int mip_level, int array_slice) {
    if (!resource) return kErrorCode_InvalidArg;
    ID3D11Device* device = Engine::GetInstance()->GetContext()->device;
    if (!device) return kErrorCode_InvalidArg;

    ReleaseResource();
    m_impl->platform = nullptr;
    m_impl->owner = nullptr;
    m_impl->mip_level = 0;
    m_impl->array_slice = 0;
    m_impl->platform = XG_NEW_ALIGNED(16) PlatformSurface();
    if (!m_impl->platform) return kErrorCode_Failed;

    HRESULT hr = DXGI_ERROR_INVALID_CALL;
    {
        const Texture2DDesc* desc = static_cast<Texture2D*>(resource)->m_desc;
        ComPtr<ID3D11Resource> texture;
        ID3D11ShaderResourceView* view = static_cast<ID3D11ShaderResourceView*>(resource->GetResource());
        if (!view) {
            if (m_impl->platform) {
                DestroyPlatformSurface(m_impl->platform);
                m_impl->platform = nullptr;
            }
            return kErrorCode_Error;
        }
        view->GetResource(texture.GetAddressOf());
        if (desc->flags & 2) {
            D3D11_RENDER_TARGET_VIEW_DESC view_desc;
            view_desc.Format = static_cast<DXGI_FORMAT>(kTextureFormatTable[static_cast<unsigned char>(desc->format)]);
            view_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
            view_desc.Texture2D.MipSlice = 0;
            ID3D11RenderTargetView** out = m_impl->platform->render_target.ReleaseAndGetAddressOf();
            hr = device->CreateRenderTargetView(texture.Get(), &view_desc, out);
        } else if (desc->flags & 4) {
            D3D11_DEPTH_STENCIL_VIEW_DESC view_desc;
            view_desc.Format = static_cast<DXGI_FORMAT>(kTextureFormatTable[static_cast<unsigned char>(desc->format)]);
            view_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
            view_desc.Flags = 0;
            view_desc.Texture2D.MipSlice = 0;
            ID3D11DepthStencilView** out = m_impl->platform->depth_stencil.ReleaseAndGetAddressOf();
            hr = device->CreateDepthStencilView(texture.Get(), &view_desc, out);
        }
        texture.As(&m_impl->platform->texture);
    }
    if (FAILED(hr)) {
        m_impl->platform->render_target.Reset();
        m_impl->platform->depth_stencil.Reset();
        m_impl->platform->texture.Reset();
        if (m_impl->platform) {
            DestroyPlatformSurface(m_impl->platform);
            m_impl->platform = nullptr;
        }
        return hr == E_INVALIDARG ? kErrorCode_InvalidName : kErrorCode_Error;
    }
    m_impl->owner = resource;
    m_impl->mip_level = mip_level;
    m_impl->array_slice = array_slice;
    return kErrorCode_Success;
}

void* Surface::GetResource() {
    return m_impl->platform;
}

void Surface::ReleaseResource() {
    if (m_impl->platform) {
        DestroyPlatformSurface(m_impl->platform);
        m_impl->platform = nullptr;
    }
}

}  // namespace GE
}  // namespace XG
