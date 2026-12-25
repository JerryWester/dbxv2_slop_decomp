#include "Eva/EmConstantBuffer.h"

namespace XG {
namespace Eva {

enum {
    CMD_SET_COMPUTE_CONSTANT_BUFFER = 0x36,  // GUESS name
};

static const GE::ShaderStage kComputeStage = (GE::ShaderStage)5;  // GUESS name
static const unsigned int kMaxConstantBufferSlots = 14;  // D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT

static inline EmResBuffer& resBuffer() {
    return EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer;
}

__declspec(noinline) EmResult EmConstantBuffer::Create(const GE::ConstantBufferCreationDesc& desc) {
    GE::EngineLock lock;
    EmResult result = (EmResult)0;
    if (GE::CreateConstantBuffer(desc, &m_buffer, nullptr) != kErrorCode_Success) result = (EmResult)-1;
    return result;
}

void EmConstantBuffer::Release() { resBuffer().m_constant_buffers.Push(this); }

void EmConstantBuffer::ReleaseDirect() {
    GE::EngineLock lock;
    GE::ConstantBuffer* buffer = m_buffer;
    if (buffer) {
        if (_InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&buffer->m_ref), -1) == 1)
            GE::ResourceManager::GetInstancePtr()->Release(buffer);
        m_buffer = nullptr;
    }
}

// Only compute shaders take constant buffers through Eva.
static inline void constantBufferPacket(GE::DeviceBase* device, GE::ShaderStage stage,
                                       unsigned int slot, GE::ConstantBuffer* buffer) {
    if (stage != kComputeStage || slot >= kMaxConstantBufferSlots) return;
    if (buffer) buffer->AddRef();
    unsigned long long* cmd = device->m_command_list->Allocate(4, 8);
    GE::CommandArg arg;
    arg.stage = stage;
    cmd[0] = (CMD_SET_COMPUTE_CONSTANT_BUFFER << 16) | 4;
    cmd[1] = arg.u64;
    cmd[2] = slot;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void EmConstantBuffer::SetConstantBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) {
    constantBufferPacket(&context->m_ge_device_context.m_device, stage, slot, m_buffer);
}

EmConstantBufferMemoryPool* EmConstantBufferMemoryPool::m_pInstance;

EmConstantBufferMemoryPool::EmConstantBufferMemoryPool(unsigned int shift) : m_pool(shift) {}

EmConstantBufferMemoryPool::~EmConstantBufferMemoryPool() {}

EmConstantBufferMemoryPool* EmConstantBufferMemoryPool::GetInstance() { return m_pInstance; }

void EmConstantBufferMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW_ALIGNED(16) EmConstantBufferMemoryPool(shift);
}

void EmConstantBufferMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmConstantBufferMemoryPool::CreateAddCB(const GE::ConstantBufferCreationDesc& desc) {
    unsigned int handle = m_pool.Add();
    EmConstantBuffer* buffer = m_pool.Find(handle);
    if (buffer->Create(desc)) {
        buffer->Release();
        m_pool.Remove(handle);
        return (unsigned int)-1;
    }
    return handle;
}

void EmConstantBufferMemoryPool::Remove(unsigned int handle) {
    m_pool.Find(handle)->Release();
    m_pool.Remove(handle);
}

void EmConstantBufferMemoryPool::SafeRemove(unsigned int& handle) {
    if (handle != (unsigned int)-1) {
        Remove(handle);
        handle = (unsigned int)-1;
    }
}

void EmConstantBufferMemoryPool::Release() {
    for (EmConstantBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) buffer->Release();
    m_pool.Clear();
}

void EmConstantBufferMemoryPool::SetConstantBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                                   unsigned int handle) {
    m_pool.Lookup(handle)->SetConstantBuffer(context, stage, slot);
}

unsigned int EmConstantBufferMemoryPool::GetByteSize() {
    unsigned int size = 0;
    for (EmConstantBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) size += buffer->GetByteSize();
    return size;
}

}  // namespace Eva
}  // namespace XG
