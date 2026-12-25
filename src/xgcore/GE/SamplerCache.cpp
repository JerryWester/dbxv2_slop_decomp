#include "GE/SamplerCache.h"

// Called in retail, not expanded (0x1800eade0, 0x1800eb540, 0x1800eb5b0).
typedef std::_Tree<std::_Tmap_traits<XG::GE::SamplerCreationDesc, XG::GE::Sampler*,
    std::less<XG::GE::SamplerCreationDesc>,
    XG::GE::PoolAllocator<std::pair<const XG::GE::SamplerCreationDesc, XG::GE::Sampler*>>, false>> SamplerTree;
extern template SamplerTree::iterator SamplerTree::erase(SamplerTree::const_iterator);

namespace XG {
namespace GE {

Sampler* PlatformResourcePool::Find(const SamplerCreationDesc& desc) {
    SamplerMap::iterator it = m_samplers.find(desc);
    if (it == m_samplers.end()) return nullptr;
    Sampler* sampler = it->second;
    if (sampler->m_ref == 0) {
        m_samplers.erase(it);
        return nullptr;
    }
    sampler->AddRef();
    return sampler;
}

void PlatformResourcePool::Collect() {
    for (SamplerMap::iterator it = m_samplers.begin(); it != m_samplers.end();) {
        if (it->second->m_ref == 0) {
            it = m_samplers.erase(it);
        } else {
            ++it;
        }
    }
}

int PlatformResourceManager::Add(const SamplerCreationDesc& desc, Sampler* sampler) {
    ScopedCS lock(m_cs);
    if (!m_pool) return 0;
    return m_pool->Add(desc, sampler);
}

}  // namespace GE
}  // namespace XG
