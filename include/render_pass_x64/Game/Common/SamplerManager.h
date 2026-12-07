#pragma once
// XG::Game::Common::SamplerManager: a fixed table of sampler handles in
// EmSamplerMemoryPool, addressed by a small id. GameRenderPass owns one.
#include "XG/Api.h"
#include "Eva/EmSampler.h"
#include "Eva/EmSprite.h"
#include "GE/Device.h"
#include "GE/Resource.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Common {

class RENDERPASS_API SamplerManager {
public:
    SamplerManager();
    virtual ~SamplerManager();

    int Initialize(unsigned int num);
    void Finalize();

    int CreateSampler(unsigned int id, const GE::SamplerCreationDesc& desc) {
        if (m_samplers && id < m_num && m_samplers[id] == 0xffffffff) {
            Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
            if (pool) {
                m_samplers[id] = pool->CreateAddSampler(desc);
                return m_samplers[id] != 0xffffffff;
            }
        }
        return 0;
    }
    int CreateSampler(unsigned int id, Eva::EmTextureAddress address_u, Eva::EmTextureAddress address_v,
                      Eva::EmTextureFilter filter_min, Eva::EmTextureFilter filter_mag,
                      Eva::EmTextureFilter filter_mip);
    int CreateSampler(unsigned int id, Eva::EmTextureAddress address_u, Eva::EmTextureAddress address_v,
                      Eva::EmTextureFilter filter_min, Eva::EmTextureFilter filter_mag,
                      Eva::EmTextureFilter filter_mip, Eva::EmTexCmpType comparison, Eva::EmColor32 border_color);
    void SetSampler(Eva::EmDrawContext* context, unsigned int slot, unsigned int id, GE::ShaderStage stage) const;

private:
    void destroySampler(unsigned int id) {
        if (m_samplers && id < m_num) {
            Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
            if (pool) pool->SafeRemove(m_samplers[id]);
        }
    }

    unsigned int* m_samplers;  // 0x08 EmSamplerMemoryPool handles, -1 when free
    unsigned int m_num;        // 0x10
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
