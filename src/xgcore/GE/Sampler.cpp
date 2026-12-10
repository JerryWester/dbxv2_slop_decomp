#include "GE/Resource.h"
#include "XG/Heap.h"

namespace XG {
namespace GE {

extern "C" ErrorCode sub_180101b40(const SamplerCreationDesc* desc, Sampler::PlatformSampler** out_platform);

namespace {
struct D3D11Unknown {
    virtual long QueryInterface(const void*, void**) = 0;
    virtual unsigned long AddRef() = 0;
    virtual unsigned long Release() = 0;
};

void releasePlatformSampler(Sampler::PlatformSampler* platform) {
    if (platform) {
        if (platform->state) {
            void* s = platform->state;
            platform->state = nullptr;
            static_cast<D3D11Unknown*>(s)->Release();
        }
        delete platform;
    }
}
}  // namespace

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
Sampler::Sampler() : Resource(0xf) {
    m_impl = XG_NEW Impl();
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
Sampler::~Sampler() {
    if (m_impl) {
        releasePlatformSampler(m_impl->platform);
        delete m_impl;
    }
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
ErrorCode Sampler::Create(const SamplerCreationDesc& desc) {
    PlatformSampler* created = nullptr;
    ErrorCode err = sub_180101b40(&desc, &created);
    if (err != 0) {
        return err;
    }
    PlatformSampler* old = m_impl->platform;
    m_impl->platform = created;
    releasePlatformSampler(old);
    return static_cast<ErrorCode>(0);
}

void* Sampler::GetPlatformResource() {
    return m_impl->platform;
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
void Sampler::ReleaseResource() {
    PlatformSampler* old = m_impl->platform;
    m_impl->platform = nullptr;
    releasePlatformSampler(old);
}

}  // namespace GE
}  // namespace XG
