// The D3D11 side of the vertex, index and generic buffers.
#include <d3d11.h>
#include "GE/D3D11Error.h"
#include "GE/Device.h"
#include "GE/Resource.h"
#include "XG/ComPtr.h"

namespace XG {
namespace GE {

extern const unsigned int kTextureFormatTable[];         // dat_18033ff90, DXGI formats
unsigned int GetFormatBitsPerPixel(DXGI_FORMAT format);  // GE/FormatBits

// GUESS: the bits as in TextureCreationDesc::flags.
static inline D3D11_USAGE ToUsage(unsigned int flags) {
    D3D11_USAGE usage = D3D11_USAGE_DEFAULT;
    if (flags & 1) {
        usage = D3D11_USAGE_IMMUTABLE;
    } else if (flags & 0x2000000) {
        usage = D3D11_USAGE_IMMUTABLE;
    } else if (flags & 0x1000000) {
        usage = D3D11_USAGE_DEFAULT;
    } else if (flags & 0x10000) {
        usage = D3D11_USAGE_DYNAMIC;
    }
    return usage;
}

ErrorCode CreatePlatformVertexBuffer(const VertexBufferCreationDesc& desc, ID3D11Buffer** out) {
    ID3D11Device* device = Engine::GetInstance()->GetContext()->device;
    if (!device) return kErrorCode_InvalidArg;
    D3D11_BUFFER_DESC buffer_desc = {};
    buffer_desc.ByteWidth = desc.size;
    buffer_desc.Usage = ToUsage(desc.usage);
    buffer_desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    buffer_desc.CPUAccessFlags = buffer_desc.Usage == D3D11_USAGE_DYNAMIC ? D3D11_CPU_ACCESS_WRITE : 0;
    buffer_desc.StructureByteStride = desc.stride;
    D3D11_SUBRESOURCE_DATA data;
    data.pSysMem = desc.data;
    data.SysMemPitch = 0;
    data.SysMemSlicePitch = 0;
    return ToErrorCode(device->CreateBuffer(&buffer_desc, desc.data ? &data : nullptr, out));
}

ErrorCode CreatePlatformIndexBuffer(const IndexBufferCreationDesc& desc, ID3D11Buffer** out) {
    ID3D11Device* device = Engine::GetInstance()->GetContext()->device;
    if (!device) return kErrorCode_InvalidArg;
    D3D11_BUFFER_DESC buffer_desc = {};
    buffer_desc.ByteWidth = desc.size;
    buffer_desc.Usage = ToUsage(desc.usage);
    buffer_desc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    buffer_desc.CPUAccessFlags = buffer_desc.Usage == D3D11_USAGE_DYNAMIC ? D3D11_CPU_ACCESS_WRITE : 0;
    buffer_desc.StructureByteStride =
        static_cast<unsigned char>(GetFormatBitsPerPixel(
            static_cast<DXGI_FORMAT>(kTextureFormatTable[static_cast<unsigned char>(desc.format)]))) / 8u;
    D3D11_SUBRESOURCE_DATA data;
    data.pSysMem = desc.data;
    data.SysMemPitch = 0;
    data.SysMemSlicePitch = 0;
    return ToErrorCode(device->CreateBuffer(&buffer_desc, desc.data ? &data : nullptr, out));
}

// The views of a generic buffer: with a format, as raw bytes, or as an array
// of structures. A view for writing is made only on demand.
ErrorCode CreatePlatformGenericBufferViews(ID3D11Device* device, GenericBufferType type,
                                           const GenericBufferCreationDesc& desc, ID3D11Buffer* buffer,
                                           ID3D11ShaderResourceView** out_view,
                                           ID3D11UnorderedAccessView** out_rw_view) {
    D3D11_SHADER_RESOURCE_VIEW_DESC view_desc = {};
    D3D11_UNORDERED_ACCESS_VIEW_DESC rw_view_desc = {};
    if (type == 0) {
        if (!(desc.flags & 0x100)) return kErrorCode_InvalidArg;
        DXGI_FORMAT format = *reinterpret_cast<const DXGI_FORMAT*>(&desc.format);
        view_desc.Format = format;
        view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
        view_desc.Buffer.FirstElement = 0;
        view_desc.Buffer.NumElements = desc.unk18;
        rw_view_desc.Format = format;
        rw_view_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
        rw_view_desc.Buffer.FirstElement = 0;
        rw_view_desc.Buffer.NumElements = desc.unk18;
        rw_view_desc.Buffer.Flags = 0;
    } else if (type == 1) {
        if (!(desc.flags & 0x200)) return kErrorCode_InvalidArg;
        view_desc.Format = DXGI_FORMAT_R32_TYPELESS;
        view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFEREX;
        view_desc.BufferEx.FirstElement = 0;
        view_desc.BufferEx.NumElements = desc.size / 4;
        view_desc.BufferEx.Flags = D3D11_BUFFEREX_SRV_FLAG_RAW;
        rw_view_desc.Format = DXGI_FORMAT_R32_TYPELESS;
        rw_view_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
        rw_view_desc.Buffer.FirstElement = 0;
        rw_view_desc.Buffer.NumElements = desc.size / 4;
        rw_view_desc.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_RAW;
    } else if (type == 2) {
        if (!(desc.flags & 0x400)) return kErrorCode_InvalidArg;
        view_desc.Format = DXGI_FORMAT_UNKNOWN;
        view_desc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
        view_desc.Buffer.FirstElement = 0;
        view_desc.Buffer.NumElements = desc.count;
        rw_view_desc.Format = DXGI_FORMAT_UNKNOWN;
        rw_view_desc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
        rw_view_desc.Buffer.FirstElement = 0;
        rw_view_desc.Buffer.NumElements = desc.count;
        if (desc.flags & 0x2000) rw_view_desc.Buffer.Flags |= D3D11_BUFFER_UAV_FLAG_COUNTER;
        if (desc.flags & 0x1000) rw_view_desc.Buffer.Flags |= D3D11_BUFFER_UAV_FLAG_APPEND;
    } else {
        return kErrorCode_InvalidArg;
    }

    ComPtr<ID3D11ShaderResourceView> view;
    ComPtr<ID3D11UnorderedAccessView> rw_view;
    HRESULT hr = device->CreateShaderResourceView(buffer, &view_desc, view.ReleaseAndGetAddressOf());
    if (FAILED(hr)) return ToErrorCode(hr);
    if (desc.flags & 0x1000000) {
        hr = device->CreateUnorderedAccessView(buffer, &rw_view_desc, rw_view.ReleaseAndGetAddressOf());
        if (FAILED(hr)) return ToErrorCode(hr);
    }
    view.CopyTo(out_view);
    rw_view.CopyTo(out_rw_view);
    return kErrorCode_Success;
}

}  // namespace GE
}  // namespace XG
