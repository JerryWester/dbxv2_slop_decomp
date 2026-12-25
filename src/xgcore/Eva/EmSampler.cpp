#include "Eva/EmSampler.h"

namespace XG {
namespace Eva {

enum {
    CMD_SET_SAMPLER = 0x1d,  // GUESS name
};

static const unsigned int kMaxSamplerSlots = 16;  // D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT

static inline EmResBuffer& resBuffer() {
    return EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer;
}

__declspec(noinline) EmResult EmSampler::Create(const GE::SamplerCreationDesc& desc) {
    GE::EngineLock lock;
    EmResult result = (EmResult)0;
    if (GE::CreateSampler(desc, &m_sampler, nullptr) != kErrorCode_Success) result = (EmResult)-1;
    return result;
}

void EmSampler::Release() { resBuffer().m_samplers.Push(this); }

static inline void samplerPacket(GE::DeviceBase* device, GE::ShaderStage stage,
                                unsigned int slot, GE::Sampler* sampler) {
    if (slot >= kMaxSamplerSlots) return;
    if (sampler) sampler->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(4, 8);
    GE::CommandArg arg;
    arg.stage = stage;
    cmd[0] = (CMD_SET_SAMPLER << 16) | 4;
    cmd[1] = arg.u64;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(sampler);
}

void EmSampler::SetSampler(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) {
    samplerPacket(&context->m_ge_device_context.m_device, stage, slot, m_sampler);
}

EmSamplerMemoryPool* EmSamplerMemoryPool::m_pInstance;

EmSamplerMemoryPool::EmSamplerMemoryPool(unsigned int shift) : m_pool(shift) {}

EmSamplerMemoryPool::~EmSamplerMemoryPool() {}

EmSamplerMemoryPool* EmSamplerMemoryPool::GetInstance() { return m_pInstance; }

void EmSamplerMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW_ALIGNED(16) EmSamplerMemoryPool(shift);
}

void EmSamplerMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmSamplerMemoryPool::CreateAddSampler(const GE::SamplerCreationDesc& desc) {
    unsigned int handle = m_pool.Add();
    EmSampler* sampler = m_pool.Find(handle);
    if (sampler->Create(desc)) {
        sampler->Release();
        m_pool.Remove(handle);
        return (unsigned int)-1;
    }
    return handle;
}

void EmSamplerMemoryPool::Remove(unsigned int handle) {
    m_pool.Find(handle)->Release();
    m_pool.Remove(handle);
}

void EmSamplerMemoryPool::SafeRemove(unsigned int& handle) {
    if (handle != (unsigned int)-1) {
        Remove(handle);
        handle = (unsigned int)-1;
    }
}

void EmSamplerMemoryPool::Release() {
    for (EmSampler* sampler = m_pool.GetFirst(); sampler; sampler = m_pool.GetNext()) sampler->Release();
    m_pool.Clear();
}

void EmSamplerMemoryPool::SetSampler(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                     unsigned int handle) {
    GetSampler(handle)->SetSampler(context, stage, slot);
}

EmSampler* EmSamplerMemoryPool::GetSampler(unsigned int handle) { return m_pool.Lookup(handle); }

}  // namespace Eva
}  // namespace XG
