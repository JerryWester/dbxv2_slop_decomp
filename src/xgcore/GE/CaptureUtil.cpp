#include "GE/CaptureUtil.h"
#include "GE/Device.h"

enum D3DX11_IMAGE_FILE_FORMAT {
    D3DX11_IFF_BMP = 0,
    D3DX11_IFF_JPG = 1,
    D3DX11_IFF_PNG = 3,
    D3DX11_IFF_DDS = 4,
    D3DX11_IFF_TIFF = 10,
    D3DX11_IFF_GIF = 11,
    D3DX11_IFF_WMP = 12,
    D3DX11_IFF_FORCE_DWORD = 0x7fffffff,
};

extern "C" __declspec(dllimport) long __stdcall D3DX11SaveTextureToFileA(
    ID3D11DeviceContext* pContext,
    ID3D11Resource* pSrcTexture,
    D3DX11_IMAGE_FILE_FORMAT DestFormat,
    const char* pDestFile);

namespace XG {
namespace GE {

void CaptureUtil::Capture(RawSurface* surface, const char* path, const Rect<int>* rect, Format format) {
    (void)rect;
    if (!surface || !path || path[0] == '\0') {
        return;
    }

    ID3D11DeviceContext* context = Engine::GetInstance()->GetContext()->context;
    D3DX11_IMAGE_FILE_FORMAT file_format = D3DX11_IFF_FORCE_DWORD;
    switch (format) {
    case Format_BMP:
        file_format = D3DX11_IFF_BMP;
        break;
    case Format_PNG:
        file_format = D3DX11_IFF_PNG;
        break;
    }

    D3DX11SaveTextureToFileA(context, surface->resource, file_format, path);
}

void CaptureUtil::Capture(const char* path, const Rect<int>* rect, Format format) {
    if (!path || path[0] == '\0') {
        return;
    }

    RawSurface* surface = Engine::GetInstance()->GetBackBuffer(0);
    Capture(surface, path, rect, format);
}

}  // namespace GE
}  // namespace XG
