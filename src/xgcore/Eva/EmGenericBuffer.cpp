#include "Eva/EmGenericBuffer.h"
#include <string.h>

namespace XG {
namespace Eva {

// GE command ids (GUESSES from the command headers).
enum {
    CMD_CLEAR_RW_GENERIC_BUFFER_UINT = 0x0b,
    CMD_CLEAR_RW_GENERIC_BUFFER_FLOAT = 0x0c,
    CMD_COPY_STRUCTURE_COUNT = 0x0d,
};

static inline EmResBuffer& resBuffer() {
    return EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer;
}

static inline void pushClearCommand(EmDrawContext* context, unsigned int id, GE::GenericBuffer* buffer,
                                    GE::GenericBufferType type, const void* values) {
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(7, 8);
    GE::CommandArg arg;
    arg.buffer_type = type;
    cmd[0] = (id << 16) | 7;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
    reinterpret_cast<GE::CommandArg*>(cmd)[2] = arg;
    memcpy(&cmd[3], values, 16);
}

GE::GenericBuffer* EmGenericBuffer::GetBufferPointer() { return m_buffer; }

unsigned int EmGenericBuffer::GetByteSize() const {
    if (!m_buffer) return 0;
    return m_buffer->m_desc->size;
}

__declspec(noinline) EmResult EmGenericBuffer::Create(const GE::GenericBufferCreationDesc& desc) {
    GE::EngineLock lock;
    EmResult result = (EmResult)0;
    if (GE::CreateGenericBuffer(desc, &m_buffer, nullptr) != kErrorCode_Success) result = (EmResult)-1;
    return result;
}

void EmGenericBuffer::Release() { resBuffer().m_generic_buffers.Push(this); }

void EmGenericBuffer::ClearRWGenericBufferUint(EmDrawContext* context, GE::GenericBufferType type,
                                               const unsigned int values[4]) {
    GE::GenericBuffer* buffer = m_buffer;
    if (!buffer) return;
    buffer->AddRef();
    pushClearCommand(context, CMD_CLEAR_RW_GENERIC_BUFFER_UINT, buffer, type, values);
}

void EmGenericBuffer::ClearRWGenericBufferFloat(EmDrawContext* context, GE::GenericBufferType type,
                                                const float values[4]) {
    GE::GenericBuffer* buffer = m_buffer;
    if (!buffer) return;
    buffer->AddRef();
    pushClearCommand(context, CMD_CLEAR_RW_GENERIC_BUFFER_FLOAT, buffer, type, values);
}

void EmGenericBuffer::CopyStructureCountTo(EmDrawContext* context, EmGenericBuffer* dst, unsigned int offset) {
    GE::GenericBuffer* dst_buffer = dst->m_buffer;
    GE::GenericBuffer* src_buffer = m_buffer;
    if (!dst_buffer && !src_buffer) return;
    dst_buffer->AddRef();
    src_buffer->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_COPY_STRUCTURE_COUNT << 16) | 4;
    cmd[1] = reinterpret_cast<unsigned long long>(dst_buffer);
    cmd[2] = offset;
    cmd[3] = reinterpret_cast<unsigned long long>(src_buffer);
}

void EmGenericBuffer::SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                       GE::GenericBufferType type) {
    context->m_ge_device_context.m_device.SetGenericBuffer(stage, slot, type, m_buffer);
}

void EmGenericBuffer::SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                         GE::GenericBufferType type, unsigned int initial_count) {
    context->m_ge_device_context.m_device.SetRWGenericBuffer(stage, slot, type, m_buffer, initial_count);
}

EmGenericBufferMemoryPool* EmGenericBufferMemoryPool::m_pInstance;

EmGenericBufferMemoryPool::EmGenericBufferMemoryPool(unsigned int shift) : m_pool(shift) {}

EmGenericBufferMemoryPool::~EmGenericBufferMemoryPool() {}

EmGenericBufferMemoryPool* EmGenericBufferMemoryPool::GetInstance() { return m_pInstance; }

void EmGenericBufferMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW_ALIGNED(16) EmGenericBufferMemoryPool(shift);
}

void EmGenericBufferMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmGenericBufferMemoryPool::CreateAddGB(const GE::GenericBufferCreationDesc& desc) {
    unsigned int handle = m_pool.Add();
    EmGenericBuffer* buffer = m_pool.Find(handle);
    if (buffer->Create(desc)) {
        buffer->Release();
        m_pool.Remove(handle);
        return (unsigned int)-1;
    }
    return handle;
}

void EmGenericBufferMemoryPool::Remove(unsigned int handle) {
    m_pool.Find(handle)->Release();
    m_pool.Remove(handle);
}

void EmGenericBufferMemoryPool::SafeRemove(unsigned int& handle) {
    if (handle != (unsigned int)-1) {
        Remove(handle);
        handle = (unsigned int)-1;
    }
}

void EmGenericBufferMemoryPool::Release() {
    for (EmGenericBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) buffer->Release();
    m_pool.Clear();
}

EmGenericBuffer* EmGenericBufferMemoryPool::GetGenericBuffer(unsigned int handle) {
    return m_pool.Lookup(handle);
}

void EmGenericBufferMemoryPool::ClearRWGenericBufferUint(EmDrawContext* context, unsigned int handle,
                                                         GE::GenericBufferType type, const unsigned int values[4]) {
    GetGenericBuffer(handle)->ClearRWGenericBufferUint(context, type, values);
}

void EmGenericBufferMemoryPool::ClearRWGenericBufferFloat(EmDrawContext* context, unsigned int handle,
                                                          GE::GenericBufferType type, const float values[4]) {
    GetGenericBuffer(handle)->ClearRWGenericBufferFloat(context, type, values);
}

void EmGenericBufferMemoryPool::CopyStructureCount(EmDrawContext* context, unsigned int dst, unsigned int offset,
                                                   unsigned int src) {
    EmGenericBuffer* dst_buffer = m_pool.Find(dst);
    m_pool.Find(src)->CopyStructureCountTo(context, dst_buffer, offset);
}

void EmGenericBufferMemoryPool::SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                                 GE::GenericBufferType type, unsigned int handle) {
    GetGenericBuffer(handle)->SetGenericBuffer(context, stage, slot, type);
}

void EmGenericBufferMemoryPool::SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                                   GE::GenericBufferType type, unsigned int handle,
                                                   unsigned int initial_count) {
    GetGenericBuffer(handle)->SetRWGenericBuffer(context, stage, slot, type, initial_count);
}

unsigned int EmGenericBufferMemoryPool::GetByteSize() {
    unsigned int size = 0;
    for (EmGenericBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext())
        size += buffer->GetByteSize();
    return size;
}

}  // namespace Eva
}  // namespace XG
