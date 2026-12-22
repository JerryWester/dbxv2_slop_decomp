#include "RenderPass/RenderPass.h"
#include "Eva/EmSampler.h"

namespace XG {
namespace RenderPass {

extern "C" void sub_180071930(void* block);

static_assert(sizeof(StateBlock) == 0x15c, "sampler state block stride");
static_assert(sizeof(State) == 0x3a0, "render task state stride");

StateBlock::StateBlock()
    : m_clear(0, 0, 0x3f, 1.0f), m_unk134(0xffffffff), m_unk138(0xffffffff) {
    for (unsigned int i = 0; i < 8; ++i) m_samplers[i] = 0xffffffff;
    m_flags = 0;
    sub_180071930(this);
}

void StateBlock::CreateSamplers() {
    for (unsigned int i = 0; i < 8; ++i) {
        if (m_samplers[i] != 0xffffffff) {
            Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
            if (pool) {
                for (unsigned int j = 0; j < 8; ++j) pool->SafeRemove(m_samplers[j]);
            }
            break;
        }
    }
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool) {
        GE::SamplerCreationDesc desc;
        for (unsigned int i = 0; i < 8; ++i) {
            const TextureDesc::Entry& entry = m_textures.entries[i];
            desc.address_u = entry.address_u;
            desc.address_v = entry.address_v;
            desc.filter_min = entry.filter_min;
            desc.filter_mag = entry.filter_mag;
            desc.filter_mip = entry.filter_mip;
            m_samplers[i] = pool->CreateAddSampler(desc);
        }
    }
}

}  // namespace RenderPass
}  // namespace XG
