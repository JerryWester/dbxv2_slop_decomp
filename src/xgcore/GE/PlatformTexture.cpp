// The D3D11 side of Texture2D: the parts that do not allocate.
#include <d3d11.h>
#include "GE/D3D11Error.h"
#include "GE/Resource.h"
#include "XG/ComPtr.h"

namespace XG {
namespace GE {

extern const unsigned int kTextureFormatTable[];  // dat_18033ff90, DXGI formats

enum { TEXTURE_FORMAT_COUNT = 24 };

// The index of a DXGI format in the table, 0 for one that it does not have.
static inline unsigned int FindTextureFormat(DXGI_FORMAT format) {
    for (unsigned int i = 0; i < TEXTURE_FORMAT_COUNT; ++i) {
        if (kTextureFormatTable[i] == format) return i;
    }
    return 0;
}

// The views of a texture: for reading, and for writing if it was made for that.
ErrorCode CreatePlatformTextureViews(ID3D11Device* device, const PlatformTextureDesc& desc,
                                     const D3D11_TEXTURE2D_DESC& texture_desc, ID3D11Texture2D* texture,
                                     ID3D11ShaderResourceView** out_view, ID3D11UnorderedAccessView** out_rw_view) {
    ComPtr<ID3D11ShaderResourceView> view;
    {
        D3D11_SHADER_RESOURCE_VIEW_DESC view_desc = {};
        view_desc.Format = texture_desc.Format;
        if (desc.array_size == 6) {
            view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
            view_desc.TextureCube.MipLevels = desc.mip_levels;
        } else {
            view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            view_desc.Texture2D.MipLevels = desc.mip_levels;
        }
        HRESULT hr = device->CreateShaderResourceView(texture, &view_desc, view.ReleaseAndGetAddressOf());
        if (FAILED(hr)) return ToErrorCode(hr);
    }
    ComPtr<ID3D11UnorderedAccessView> rw_view;
    if (texture_desc.BindFlags & D3D11_BIND_UNORDERED_ACCESS) {
        D3D11_UNORDERED_ACCESS_VIEW_DESC rw_view_desc = {};
        rw_view_desc.Format = texture_desc.Format;
        if (desc.array_size == 6) {
            rw_view_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2DARRAY;
            rw_view_desc.Texture2DArray.MipSlice = 0;
            rw_view_desc.Texture2DArray.FirstArraySlice = 0;
            rw_view_desc.Texture2DArray.ArraySize = 6;
        } else {
            rw_view_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
            rw_view_desc.Texture2D.MipSlice = 0;
        }
        HRESULT hr = device->CreateUnorderedAccessView(texture, &rw_view_desc, rw_view.ReleaseAndGetAddressOf());
        if (FAILED(hr)) return ToErrorCode(hr);
    }
    view.CopyTo(out_view);
    rw_view.CopyTo(out_rw_view);
    return kErrorCode_Success;
}

void UpdateTextureDesc(Texture2DDesc* desc, PlatformResource* platform) {
    D3D11_TEXTURE2D_DESC texture_desc;
    static_cast<ID3D11Texture2D*>(platform->texture)->GetDesc(&texture_desc);
    desc->width = texture_desc.Width;
    desc->height = texture_desc.Height;
    desc->mip_levels = texture_desc.MipLevels;
    desc->dimension = texture_desc.ArraySize;
    desc->format = FindTextureFormat(texture_desc.Format);
}

}  // namespace GE
}  // namespace XG
