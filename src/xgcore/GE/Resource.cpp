#include "GE/Resource.h"
#include "XG/Heap.h"
#include <d3d11.h>

namespace XG {
namespace GE {

struct EngineDevice {
    ID3D11Device* device;          // 0x00
    ID3D11DeviceContext* context;  // 0x08
};

struct BackBufferDesc {
    unsigned char unk00[0x18];
    unsigned int width;   // 0x18
    unsigned int height;  // 0x1c
};

class Engine {
public:
    virtual void vf00();
    virtual void vf08();
    virtual void vf10();
    virtual void vf18();
    virtual void vf20();
    virtual void vf28();
    virtual void vf30();
    virtual void vf38();
    virtual void vf40();
    virtual void vf48();
    virtual void vf50();
    virtual void vf58();
    virtual BackBufferDesc* GetBackBufferDesc();  // [12] +0x60 GUESS
    virtual void vf68();
    virtual void vf70();
    virtual void vf78();
    virtual void vf80();
    virtual void vf88();
    virtual void vf90();
    virtual void vf98();
    virtual EngineDevice* GetEngineDevice();  // [20] +0xa0

    static Engine* s_instance;
};

// Decoder made by a texture loader for one image.
class TextureDecoder {
public:
    virtual ~TextureDecoder();
    virtual ErrorCode Decode(PlatformResource** out, const TextureImageDesc& desc);  // +0x08
};

class TextureLoader {
public:
    virtual void vf00();
    virtual void vf08();
    virtual void vf10();
    virtual int CanLoad(const void* data);       // +0x18
    virtual TextureDecoder* CreateDecoder();     // +0x20
};

// Registered loaders: a list whose sentinel node is at +0x08 (GUESS: std::list).
struct TextureLoaderNode {
    TextureLoaderNode* next;  // 0x00
    TextureLoaderNode* prev;  // 0x08
    TextureLoader* loader;    // 0x10
};

struct TextureLoaderRegistry {
    void* unk00;
    TextureLoaderNode* head;  // 0x08
};

extern TextureLoaderRegistry* g_texture_loaders;  // dat_1805f8080
extern const unsigned int kTextureFormatTable[];  // dat_18033ff90, DXGI formats

void DeletePlatformResource(PlatformResource* platform);                              // sub_180101220
ErrorCode CreatePlatformTexture(const PlatformTextureDesc& desc, const void* data, PlatformResource** out);  // sub_180102fb0
ErrorCode CreatePlatformTextureFromResource(void* resource, PlatformResource** out);  // sub_180103230
void UpdateTextureDesc(Texture2DDesc* desc, PlatformResource* platform);             // sub_180103500
unsigned int GetFormatBitsPerPixel(DXGI_FORMAT format);                               // sub_180103f00

static_assert(sizeof(TextureCreationDesc) == 0x20, "TextureCreationDesc size");
static_assert(sizeof(Texture2DDesc) == 0x50, "Texture2DDesc size");
static_assert(sizeof(Texture2D) == 0x30, "Texture2D size");

Resource::~Resource() {}

// AddRef is defined inline in the header (LTCG inlined it everywhere).

unsigned int Resource::Release() {
    unsigned int count = _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&m_ref), -1);
    if (count == 1) ResourceManager::GetInstancePtr()->Release(this);
    return count;
}

unsigned int Resource::GetRef() const { return m_ref; }

int Resource::IsShared() const { return m_shared; }

void* Resource::GetPlatformResource() { return nullptr; }

int Texture2D::IsCubeMap() const { return m_desc->dimension == 6; }

void* Texture2D::GetResource() {
    PlatformResource* platform = m_desc->platform;
    if (!platform) return nullptr;
    return platform->resource;
}

void* Texture2D::GetPlatformResource() { return m_desc->platform; }

Texture2D::Texture2D() : Resource(1) {
    Texture2DDesc* desc = XG_NEW_ALIGNED(16) Texture2DDesc;
    if (desc) {
        desc->width = 0;
        desc->height = 0;
        desc->format = 0;
        desc->mip_levels = 1;
        desc->dimension = 1;
        desc->flags = 0;
        desc->scale = 0.0f;
        desc->unk1c = 0;
        desc->platform_desc.width = 0;
        desc->platform_desc.height = 0;
        desc->platform_desc.mip_levels = 1;
        desc->platform_desc.array_size = 1;
        desc->platform_desc.unk30 = 0;
        desc->platform_desc.usage = 0;
        desc->platform_desc.format = 0;
        desc->platform_desc.bind_flags = D3D11_BIND_SHADER_RESOURCE;
        desc->platform_desc.cpu_access = 0;
        desc->platform = nullptr;
    }
    m_desc = desc;
}

Texture2D::~Texture2D() {
    Texture2DDesc* desc = m_desc;
    if (desc) {
        if (desc->platform) DeletePlatformResource(desc->platform);
        delete desc;
    }
}

void Texture2D::ReleaseResource() {
    Texture2DDesc* desc = m_desc;
    PlatformResource* platform = desc->platform;
    desc->platform = nullptr;
    if (platform) DeletePlatformResource(platform);
}

ErrorCode Texture2D::Create(const TextureCreationDesc& desc) {
    Texture2D::ReleaseResource();
    PlatformTextureDesc* platform_desc = &m_desc->platform_desc;
    platform_desc->width = desc.width;
    platform_desc->height = desc.height;
    platform_desc->mip_levels = desc.mip_levels;
    platform_desc->array_size = desc.dimension;
    unsigned int flags = desc.flags;
    unsigned int usage;
    if (flags & 1) {
        usage = D3D11_USAGE_IMMUTABLE;
    } else if (flags & 0x2000000) {
        usage = D3D11_USAGE_IMMUTABLE;
    } else if (flags & 0x1000000) {
        usage = D3D11_USAGE_DEFAULT;
    } else {
        usage = (flags & 0x10000) ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT;
    }
    platform_desc->usage = usage;
    platform_desc->format = kTextureFormatTable[(unsigned char)desc.format];
    if (desc.flags & 2) platform_desc->bind_flags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    if (desc.flags & 0x10000) platform_desc->cpu_access |= D3D11_CPU_ACCESS_WRITE;
    if (desc.flags & 0x1000000) platform_desc->bind_flags |= D3D11_BIND_UNORDERED_ACCESS;
    if (desc.scale > 0.0f) {
        unsigned int width = Engine::s_instance->GetBackBufferDesc()->width;
        unsigned int height = Engine::s_instance->GetBackBufferDesc()->height;
        platform_desc->width = (unsigned int)(width * desc.scale);
        platform_desc->height = (unsigned int)(height * desc.scale);
    }
    PlatformResource* platform = nullptr;
    ErrorCode result = CreatePlatformTexture(*platform_desc, nullptr, &platform);
    if (result == kErrorCode_Success) {
        Texture2DDesc* own = m_desc;
        PlatformResource* old = own->platform;
        own->platform = platform;
        if (old) DeletePlatformResource(old);
        *static_cast<TextureCreationDesc*>(m_desc) = desc;
        UpdateTextureDesc(m_desc, m_desc->platform);
    }
    return result;
}

ErrorCode Texture2D::Create(const TextureImageDesc& desc) {
    Texture2D::ReleaseResource();
    PlatformResource* platform = nullptr;
    TextureLoaderRegistry* registry = g_texture_loaders;
    TextureLoaderNode* node = registry->head->next;
    for (; node != registry->head; node = node->next) {
        if (node->loader->CanLoad(desc.data)) break;
    }
    if (node == registry->head) return kErrorCode_NotFound;
    TextureLoader* loader = node->loader;
    if (!loader) return kErrorCode_NotFound;
    TextureDecoder* decoder = loader->CreateDecoder();
    ErrorCode result = decoder->Decode(&platform, desc);
    if (result != kErrorCode_Success) {
        delete decoder;
        return result;
    }
    delete decoder;
    Texture2DDesc* own = m_desc;
    PlatformResource* old = own->platform;
    own->platform = platform;
    if (old) DeletePlatformResource(old);
    UpdateTextureDesc(m_desc, m_desc->platform);
    return kErrorCode_Success;
}

ErrorCode Texture2D::Create(void* resource) {
    if (!resource) return kErrorCode_InvalidArg;
    PlatformResource* platform = nullptr;
    ErrorCode result = CreatePlatformTextureFromResource(resource, &platform);
    if (result != kErrorCode_Success) return result;
    Texture2DDesc* own = m_desc;
    PlatformResource* old = own->platform;
    own->platform = platform;
    if (old) DeletePlatformResource(old);
    UpdateTextureDesc(m_desc, m_desc->platform);
    m_desc->flags |= 1;
    m_shared = 1;
    return kErrorCode_Success;
}

ErrorCode Texture2D::Map(const TextureMapIndex& index, TextureMap& map) {
    Texture2DDesc* desc = m_desc;
    PlatformResource* platform = desc->platform;
    if (!platform || !platform->texture) return kErrorCode_InvalidArg;
    if ((desc->flags & 0x10001) != 0x10000) return kErrorCode_InvalidArg;
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    if (!ctx) return kErrorCode_InvalidArg;
    D3D11_MAPPED_SUBRESOURCE mapped = {0};
    ID3D11Resource* resource = static_cast<ID3D11Resource*>(m_desc->platform->texture);
    HRESULT hr = ctx->Map(resource, D3D11CalcSubresource(index.mip, index.slice, index.mip_levels),
                          D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(hr)) {
        switch (hr) {
            case E_OUTOFMEMORY:
                return kErrorCode_Failed;
            case DXGI_ERROR_INVALID_CALL:
                return kErrorCode_InvalidArg;
            default:
                return kErrorCode_Error;
        }
    }
    map.pitch = mapped.RowPitch;
    map.data = mapped.pData;
    return kErrorCode_Success;
}

void Texture2D::Unmap(const TextureMapIndex&) {
    Texture2DDesc* desc = m_desc;
    PlatformResource* platform = desc->platform;
    if (!platform || !platform->resource) return;
    if (!(desc->flags & 0x10000) || (desc->flags & 1)) return;
    ID3D11DeviceContext* ctx = Engine::s_instance->GetEngineDevice()->context;
    if (!ctx) return;
    ctx->Unmap(static_cast<ID3D11Resource*>(m_desc->platform->texture), 0);
}

unsigned int Texture2D::QuerySize() const {
    const Texture2DDesc* desc = m_desc;
    if (!desc->platform) return 0;
    unsigned char bits =
        GetFormatBitsPerPixel(static_cast<DXGI_FORMAT>(kTextureFormatTable[(unsigned char)desc->format]));
    unsigned int size = 0;
    if (desc->dimension == 1) return (bits * desc->width >> 3) * desc->height;
    if (desc->dimension == 6) {
        for (unsigned int i = 0; i < desc->mip_levels; ++i) size += (bits * m_desc->width >> 3) * m_desc->height;
        size *= 6;
    }
    return size;
}

}  // namespace GE
}  // namespace XG
