#include "Game/Common/SamplerManager.h"
#include "Eva/EmSampler.h"
#include "XG/Heap.h"

using namespace XG::Eva;

namespace XG {
namespace Game {
namespace Common {

SamplerManager::SamplerManager() : m_samplers(nullptr), m_num(0) {}

SamplerManager::~SamplerManager() { Finalize(); }

int SamplerManager::CreateSampler(unsigned int id, const GE::SamplerCreationDesc& desc) {
    if (m_samplers && id < m_num && m_samplers[id] == 0xffffffff) {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
        if (pool) {
            m_samplers[id] = pool->CreateAddSampler(desc);
            return m_samplers[id] != 0xffffffff;
        }
    }
    return 0;
}

int SamplerManager::CreateSampler(unsigned int id, EmTextureAddress address_u, EmTextureAddress address_v,
                                  EmTextureFilter filter_min, EmTextureFilter filter_mag,
                                  EmTextureFilter filter_mip) {
    GE::SamplerCreationDesc desc;
    switch (address_u) {
    case 1: desc.address_u = 1; break;
    case 2: desc.address_u = 2; break;
    case 3: desc.address_u = 3; break;
    case 4: desc.address_u = 4; break;
    default: desc.address_u = 1; break;
    }
    switch (address_v) {
    case 1: desc.address_v = 1; break;
    case 2: desc.address_v = 2; break;
    case 3: desc.address_v = 3; break;
    case 4: desc.address_v = 4; break;
    default: desc.address_v = 1; break;
    }
    switch (filter_min) {
    case 0: desc.filter_min = 0; break;
    case 1: desc.filter_min = 1; break;
    case 2: desc.filter_min = 2; break;
    case 3: desc.filter_min = 1; break;
    default: desc.filter_min = 0; break;
    }
    switch (filter_mag) {
    case 0: desc.filter_mag = 0; break;
    case 1: desc.filter_mag = 1; break;
    case 2: desc.filter_mag = 2; break;
    case 3: desc.filter_mag = 1; break;
    default: desc.filter_mag = 0; break;
    }
    switch (filter_mip) {
    case 0: desc.filter_mip = 0; break;
    case 1: desc.filter_mip = 1; break;
    case 2: desc.filter_mip = 2; break;
    case 3: desc.filter_mip = 1; break;
    default: desc.filter_mip = 0; break;
    }
    return createSampler(id, desc);
}

int SamplerManager::CreateSampler(unsigned int id, EmTextureAddress address_u, EmTextureAddress address_v,
                                  EmTextureFilter filter_min, EmTextureFilter filter_mag, EmTextureFilter filter_mip,
                                  EmTexCmpType comparison, EmColor32 border_color) {
    GE::SamplerCreationDesc desc;
    switch (address_u) {
    case 1: desc.address_u = 1; break;
    case 2: desc.address_u = 2; break;
    case 3: desc.address_u = 3; break;
    case 4: desc.address_u = 4; break;
    default: desc.address_u = 1; break;
    }
    switch (address_v) {
    case 1: desc.address_v = 1; break;
    case 2: desc.address_v = 2; break;
    case 3: desc.address_v = 3; break;
    case 4: desc.address_v = 4; break;
    default: desc.address_v = 1; break;
    }
    switch (filter_min) {
    case 0: desc.filter_min = 0; break;
    case 1: desc.filter_min = 1; break;
    case 2: desc.filter_min = 2; break;
    case 3: desc.filter_min = 1; break;
    default: desc.filter_min = 0; break;
    }
    switch (filter_mag) {
    case 0: desc.filter_mag = 0; break;
    case 1: desc.filter_mag = 1; break;
    case 2: desc.filter_mag = 2; break;
    case 3: desc.filter_mag = 1; break;
    default: desc.filter_mag = 0; break;
    }
    switch (filter_mip) {
    case 0: desc.filter_mip = 0; break;
    case 1: desc.filter_mip = 1; break;
    case 2: desc.filter_mip = 2; break;
    case 3: desc.filter_mip = 1; break;
    default: desc.filter_mip = 0; break;
    }
    switch (comparison) {
    case 1: desc.comparison = 1; break;
    case 2: desc.comparison = 2; break;
    case 3: desc.comparison = 3; break;
    case 4: desc.comparison = 4; break;
    case 5: desc.comparison = 5; break;
    case 6: desc.comparison = 6; break;
    case 7: desc.comparison = 7; break;
    default: desc.comparison = 1; break;
    }
    desc.border_color = border_color.value;
    return createSampler(id, desc);
}

void SamplerManager::Finalize() {
    if (!m_samplers) return;
    for (unsigned int i = 0; i < m_num; ++i) {
        if (m_samplers && i < m_num) {
            EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
            if (pool) pool->SafeRemove(m_samplers[i]);
        }
    }
    if (m_samplers) {
        delete[] m_samplers;
        m_samplers = nullptr;
    }
}

int SamplerManager::Initialize(unsigned int num) {
    if (m_samplers || !num) return 0;
    m_samplers = XG_NEW unsigned int[num];
    if (m_samplers) {
        m_num = num;
        for (unsigned int i = 0; i < m_num; ++i) m_samplers[i] = 0xffffffff;
    }
    return m_samplers != nullptr;
}

void SamplerManager::SetSampler(EmDrawContext* context, unsigned int slot, unsigned int id,
                                GE::ShaderStage stage) const {
    if (!context) return;
    if (m_samplers && id < m_num && m_samplers[id] != 0xffffffff) {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
        if (pool) pool->SetSampler(context, stage, slot, m_samplers[id]);
    }
}

void SamplerManager::destroySampler(unsigned int id) {
    if (m_samplers && id < m_num) {
        EmSamplerMemoryPool* pool = EmSamplerMemoryPool::GetInstance();
        if (pool) pool->SafeRemove(m_samplers[id]);
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
