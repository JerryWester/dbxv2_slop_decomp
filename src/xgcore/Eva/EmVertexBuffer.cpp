#include "Eva/EmVertexBuffer.h"
#include <d3d11.h>
#include <string.h>

namespace XG {
namespace Eva {

// GE command ids (GUESSES from the command headers).
enum {
    CMD_CLEAR_RW_GENERIC_BUFFER_UINT = 0x0b,
    CMD_CLEAR_RW_GENERIC_BUFFER_FLOAT = 0x0c,
    CMD_SET_VERTEX_BUFFER = 0x28,
};

static const GE::GenericBufferType kVertexGenericBuffer = (GE::GenericBufferType)1;  // GUESS name

template <class T>
static inline void releaseResource(T*& member) {
    T* resource = member;
    if (resource) {
        long count = _InterlockedDecrement(reinterpret_cast<volatile long*>(&resource->m_ref));
        if (count == 0)
            GE::ResourceManager::GetInstancePtr()->Release(resource);
        member = nullptr;
    }
}

static inline EmResBuffer& resBuffer() {
    return EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer;
}

static inline void pushClearCommand(EmDrawContext* context, unsigned int id, GE::GenericBuffer* buffer,
                                    const void* values) {
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(7, 8);
    GE::CommandArg arg;
    arg.buffer_type = kVertexGenericBuffer;
    cmd[0] = (id << 16) | 7;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
    reinterpret_cast<GE::CommandArg*>(cmd)[2] = arg;
    memcpy(&cmd[3], values, 16);
}

EmVertexBuffer::EmVertexBuffer()
    : m_data(nullptr), m_size(0), m_stride(0), m_usage(EM_VERTEX_BUFFER_USAGE_NONE), m_flags(0), m_generic(nullptr),
      m_buffer(nullptr) {}

EmVertexBuffer::~EmVertexBuffer() {
    m_data = nullptr;
    m_size = 0;
    m_buffer = nullptr;
}

EmResult EmVertexBuffer::Create(const void* data, unsigned int count, unsigned int stride, unsigned int flags) {
    return Create(data, count, stride, EM_VERTEX_BUFFER_USAGE_DEFAULT, flags);
}

// Builds the GE buffers for the fields Create has just stored.
static __forceinline EmResult createBuffers(EmVertexBuffer* vb, const void* data, unsigned int stride,
                                            EmVertexBufferUsageType usage, unsigned int flags) {
    EmResult result = (EmResult)0;
    switch (usage) {
    case EM_VERTEX_BUFFER_USAGE_DEFAULT: {
        GE::VertexBufferCreationDesc desc;
        desc.size = vb->m_size;
        desc.stride = stride;
        if (flags & EM_VERTEX_BUFFER_DYNAMIC) desc.usage = 0x10000;
        desc.data = data;
        if (GE::CreateVertexBuffer(desc, &vb->m_buffer, nullptr) != kErrorCode_Success) result = (EmResult)-1;
        break;
    }
    case EM_VERTEX_BUFFER_USAGE_GENERIC:
    case EM_VERTEX_BUFFER_USAGE_GENERIC_EX: {
        GE::GenericBufferCreationDesc desc;
        desc.size = vb->m_size;
        desc.flags = usage == EM_VERTEX_BUFFER_USAGE_GENERIC_EX ? 0x1000a00 : 0xa00;
        desc.data = data;
        if (GE::CreateGenericBuffer(desc, &vb->m_generic, nullptr) != kErrorCode_Success) {
            result = (EmResult)-1;
        } else if (GE::CreateVertexBufferFromGenericBuffer(vb->m_generic, stride, &vb->m_buffer, nullptr) !=
            kErrorCode_Success) {
            vb->m_generic->Release();
            result = (EmResult)-1;
        }
        break;
    }
    default:
        result = (EmResult)-3;
        break;
    }
    return result;
}

EmResult EmVertexBuffer::Create(const void* data, unsigned int count, unsigned int stride,
                                EmVertexBufferUsageType usage, unsigned int flags) {
    GE::EngineLock lock;
    EmResult result = (EmResult)-1;
    if (count) {
        m_data = data;
        m_size = count * stride;
        m_stride = stride;
        m_usage = usage;
        m_flags = flags;
        releaseResource(m_buffer);
        releaseResource(m_generic);
        result = createBuffers(this, data, stride, usage, flags);
    }
    return result;
}

void EmVertexBuffer::Release() { resBuffer().m_vertex_buffers.Push(this); }

void EmVertexBuffer::ReleaseDirect() {
    GE::EngineLock lock;
    releaseResource(m_buffer);
    releaseResource(m_generic);
}

void EmVertexBuffer::ClearRWGenericBufferUint(EmDrawContext* context, const unsigned int values[4]) {
    GE::GenericBuffer* buffer = m_generic;
    if (!buffer) return;
    buffer->AddRef();
    pushClearCommand(context, CMD_CLEAR_RW_GENERIC_BUFFER_UINT, buffer, values);
}

void EmVertexBuffer::ClearRWGenericBufferFloat(EmDrawContext* context, const float values[4]) {
    GE::GenericBuffer* buffer = m_generic;
    if (!buffer) return;
    buffer->AddRef();
    pushClearCommand(context, CMD_CLEAR_RW_GENERIC_BUFFER_FLOAT, buffer, values);
}

void EmVertexBuffer::SetVertexBuffer(EmDrawContext* context) {
    GE::VertexBuffer* buffer = m_buffer;
    unsigned int stride = m_stride;
    if (!buffer) return;
    buffer->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(4, 8);
    cmd[0] = (CMD_SET_VERTEX_BUFFER << 16) | 4;
    cmd[1] = stride;
    cmd[2] = 0;
    cmd[3] = reinterpret_cast<unsigned long long>(buffer);
}

void EmVertexBuffer::SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) {
    if (m_generic) context->m_ge_device_context.m_device.SetGenericBuffer(stage, slot, kVertexGenericBuffer, m_generic);
}

void EmVertexBuffer::SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) {
    if (m_generic)
        context->m_ge_device_context.m_device.SetRWGenericBuffer(stage, slot, kVertexGenericBuffer, m_generic,
                                                                 (unsigned int)-1);
}

EmResult EmVertexBuffer::WriteBuffer(const void* data, unsigned int size) {
    if (m_size < size) return (EmResult)-1;
    m_data = data;
    void* dst;
    if (m_buffer->Map(&dst, 0) == kErrorCode_Success) {
        memcpy(dst, data, size);
        GE::VertexBuffer* buffer = m_buffer;
        if (buffer->m_desc->buffer)
            GE::Engine::GetInstance()->GetContext()->context->Unmap(buffer->m_desc->buffer, 0);
    }
    return (EmResult)0;
}

EmVertexBufferMemoryPool* EmVertexBufferMemoryPool::m_pInstance;

EmVertexBufferMemoryPool::EmVertexBufferMemoryPool(unsigned int shift) : m_pool(shift) {}

EmVertexBufferMemoryPool::~EmVertexBufferMemoryPool() {}

EmVertexBufferMemoryPool* EmVertexBufferMemoryPool::GetInstance() { return m_pInstance; }

void EmVertexBufferMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW EmVertexBufferMemoryPool(shift);
}

void EmVertexBufferMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmVertexBufferMemoryPool::CreateAddVB(const void* data, unsigned int count, unsigned int stride,
                                                   unsigned int flags) {
    return CreateAddVB(data, count, stride, EM_VERTEX_BUFFER_USAGE_DEFAULT, flags);
}

unsigned int EmVertexBufferMemoryPool::CreateAddVB(const void* data, unsigned int count, unsigned int stride,
                                                   EmVertexBufferUsageType usage, unsigned int flags) {
    unsigned int handle = m_pool.AddInline();
    EmVertexBufferQueue* queue = EmVertexBufferQueue::GetInstance();
    if (queue->m_mode == 0) {
        EmVertexBuffer* buffer = m_pool.Find(handle);
        if (buffer->Create(data, count, stride, usage, flags)) {
            buffer->Release();
            m_pool.Remove(handle);
            return (unsigned int)-1;
        }
    } else if (queue->m_mode == 1) {
        EmVertexBufferDesc desc;
        desc.data = data;
        desc.count = count;
        desc.stride = stride;
        desc.usage = usage;
        desc.flags = flags;
        desc.handle = handle;
        queue->Enqueue(desc);
    }
    return handle;
}

void EmVertexBufferMemoryPool::Remove(unsigned int handle) {
    m_pool.Lookup(handle)->Release();
    m_pool.Remove(handle);
}

void EmVertexBufferMemoryPool::SafeRemove(unsigned int& handle) {
    if (handle != (unsigned int)-1) {
        Remove(handle);
        handle = (unsigned int)-1;
    }
}

void EmVertexBufferMemoryPool::Release() {
    for (EmVertexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) buffer->Release();
    m_pool.Clear();
}

void EmVertexBufferMemoryPool::LostDevice() {
    for (EmVertexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) {
    }
}

void EmVertexBufferMemoryPool::ClearRWGenericBufferUint(EmDrawContext* context, unsigned int handle,
                                                        const unsigned int values[4]) {
    m_pool.Find(handle)->ClearRWGenericBufferUint(context, values);
}

void EmVertexBufferMemoryPool::ClearRWGenericBufferFloat(EmDrawContext* context, unsigned int handle,
                                                         const float values[4]) {
    m_pool.Find(handle)->ClearRWGenericBufferFloat(context, values);
}

void EmVertexBufferMemoryPool::SetVertexBuffer(EmDrawContext* context, unsigned int handle) {
    if (handle == (unsigned int)-1) return;
    m_pool.Find(handle)->SetVertexBuffer(context);
}

void EmVertexBufferMemoryPool::SetGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                                unsigned int handle) {
    m_pool.Find(handle)->SetGenericBuffer(context, stage, slot);
}

void EmVertexBufferMemoryPool::SetRWGenericBuffer(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot,
                                                  unsigned int handle) {
    m_pool.Find(handle)->SetRWGenericBuffer(context, stage, slot);
}

EmVertexBuffer* EmVertexBufferMemoryPool::GetVertexBuffer(unsigned int handle) { return m_pool.Lookup(handle); }

unsigned int EmVertexBufferMemoryPool::GetByteSize() {
    unsigned int size = 0;
    for (EmVertexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) size += buffer->m_size;
    return size;
}

EmVertexBufferQueue::EmVertexBufferQueue() : m_mode(0) {}

EmVertexBufferQueue::~EmVertexBufferQueue() {}

EmVertexBufferQueue* EmVertexBufferQueue::GetInstance() {
    static EmVertexBufferQueue s_instance;
    return &s_instance;
}

EmVertexBufferQueue* EmVertexBufferQueue::Instantiate(const char*, int, const char*) { return GetInstance(); }

EmVertexBufferCreateMode EmVertexBufferQueue::GetCreateMode() {
    return static_cast<EmVertexBufferCreateMode>(m_mode);
}

void EmVertexBufferQueue::Enqueue(EmVertexBufferDesc& desc) { m_queue.Push(desc); }

void EmVertexBufferQueue::Dequeue(EmVertexBufferDesc& desc) { desc = *m_queue.Pop(); }

void EmVertexBufferQueue::Execute(unsigned int count) {
    unsigned int done = 0;
    while (m_queue.m_count > 0) {
        if (done >= count) break;
        EmVertexBufferDesc desc = *m_queue.PopInline();
        EmVertexBufferMemoryPool* pool = EmVertexBufferMemoryPool::GetInstance();
        EmVertexBuffer* buffer = pool->m_pool.Lookup(desc.handle);
        if (buffer->Create(desc.data, desc.count, desc.stride, desc.usage, desc.flags)) pool->Remove(desc.handle);
        done += desc.count * desc.stride;
    }
}

int EmVertexBufferQueue::IsComplete() { return m_queue.m_count == 0; }

void EmVertexBufferQueue::Clear() {
    m_queue.m_count = 0;
    m_queue.m_head = m_queue.m_capacity - 1;
    m_queue.m_tail = 0;
}

}  // namespace Eva
}  // namespace XG
