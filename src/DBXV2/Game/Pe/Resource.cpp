#include "Game/Pe/Resource.h"

#include <string>

#include "Eva/EmSampler.h"
#include "GE/Resource.h"
#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Pe {

Resource::Resource() : m_file(nullptr), m_sampler(0xffffffff) {}

Resource::~Resource() {
    Common::ReleaseFile(m_file);
    m_file = nullptr;
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        pool->SafeRemove(m_sampler);
    }
}

void Resource::Load() {
    if (m_file == nullptr) {
        const std::string path("data/pe/cmn.bpe");
        m_file = Common::RequestFile(path.c_str(), 1, 0x80);
    }
    if (m_sampler == 0xffffffff) {
        Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
        if (pool != nullptr) {
            GE::SamplerCreationDesc desc;
            desc.filter_min = 1;
            desc.filter_mag = 1;
            desc.address_u = 3;
            desc.address_v = 3;
            m_sampler = pool->CreateAddSampler(desc);
        }
    }
}

}  // namespace Pe
}  // namespace Game
}  // namespace XG
