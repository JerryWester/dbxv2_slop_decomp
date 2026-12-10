#include "GE/Resource.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

struct PlatformSurface;
void DestroyPlatformSurface(PlatformSurface* surface);  // sub_180102e60
ErrorCode CreatePlatformSurface(const SurfaceCreationDesc& desc, PlatformSurface** out);  // sub_1801026b0

struct DeviceConfig {
    unsigned char unk00[0x18];
    unsigned int width;     // 0x18
    unsigned int height;    // 0x1c
    unsigned char unk20[0x38];
    SampleDesc msaa;  // 0x58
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
    virtual const DeviceConfig* GetDeviceConfig();  // [12] +0x60

    static Engine* s_instance;
};

struct SurfaceImpl {
    SurfaceCreationDesc desc;   // 0x00..0x1b
    PlatformSurface* platform;  // 0x20
    Resource* owner;            // 0x28
    int mip_level;              // 0x30
    int array_slice;            // 0x34
};

static_assert(sizeof(SurfaceCreationDesc) == 0x1c, "SurfaceCreationDesc size");
static_assert(sizeof(SurfaceImpl) == 0x38, "SurfaceImpl size");
static_assert(sizeof(Surface) == 0x30, "Surface size");

Surface::Surface() : Resource(3), m_impl(nullptr) {
    SurfaceImpl* impl = XG_NEW_ALIGNED(16) SurfaceImpl;
    if (impl) {
        impl->desc.width = 0;
        impl->desc.height = 0;
        impl->desc.format.m_raw.dxgi_format = 0;
        impl->desc.format.m_raw.unk04 = 0;
        impl->desc.screen_scale = 0.0f;
        impl->desc.msaa.count = 1;
        impl->desc.msaa.quality = 0;
        impl->platform = nullptr;
        impl->owner = nullptr;
        impl->mip_level = 0;
        impl->array_slice = 0;
    }
    m_impl = impl;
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
        unsigned int w = engine->GetDeviceConfig()->width;
        unsigned int h = engine->GetDeviceConfig()->height;
        local_desc.msaa = engine->GetDeviceConfig()->msaa;
        local_desc.width = static_cast<unsigned int>(static_cast<float>(w) * desc.screen_scale);
        local_desc.height = static_cast<unsigned int>(static_cast<float>(h) * desc.screen_scale);
    }

    ErrorCode err = CreatePlatformSurface(local_desc, &m_impl->platform);
    if (err == kErrorCode_Success) {
        m_impl->desc = local_desc;
    }
    return err;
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
