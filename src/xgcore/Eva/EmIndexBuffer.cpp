#include "Eva/EmIndexBuffer.h"
#include <d3d11.h>
#include <string.h>

namespace XG {
namespace Eva {

enum {
    CMD_SET_INDEX_BUFFER = 0x29,  // GUESS name
};

static inline void releaseBuffer(GE::IndexBuffer*& member) {
    GE::IndexBuffer* buffer = member;
    if (buffer) {
        if (_InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&buffer->m_ref), -1) == 1)
            GE::ResourceManager::GetInstancePtr()->Release(buffer);
        member = nullptr;
    }
}

static inline void unmapBuffer(GE::IndexBuffer* buffer) {
    if (buffer->m_desc->buffer)
        GE::Engine::GetInstance()->GetContext()->context->Unmap(buffer->m_desc->buffer, 0);
}

static inline EmResBuffer& resBuffer() {
    return EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer;
}

EmIndexBuffer::~EmIndexBuffer() {
    m_data = nullptr;
    m_size = 0;
    m_buffer = nullptr;
}

EmResult EmIndexBuffer::Create(const void* data, unsigned int count, EmIndexBufferElementType type,
                               unsigned int flags) {
    if (!count) return (EmResult)-1;
    if (!data) return (EmResult)-1;
    GE::IndexBufferCreationDesc desc;
    switch (type) {
    case EM_INDEX_BUFFER_ELEMENT_16:
        desc.format = 0x16;
        desc.size = count * 2;
        break;
    case EM_INDEX_BUFFER_ELEMENT_32:
        desc.format = 0x17;
        desc.size = count * 4;
        break;
    default:
        return (EmResult)-3;
    }
    if (flags & EM_INDEX_BUFFER_DYNAMIC) desc.usage = 0x10000;
    desc.data = data;
    return create(desc, data, flags);
}

// Create with the element type picked from the count. Out of line it is
// Create(data, count, flags); LTCG inlined it into EmIndexBufferQueue::Execute.
static __forceinline EmResult createAuto(EmIndexBuffer* buffer, const void* data, unsigned int count,
                                         unsigned int flags) {
    if (!count) return (EmResult)-1;
    if (!data) return (EmResult)-1;
    GE::IndexBufferCreationDesc desc;
    if (count <= 0xffff) {
        desc.format = 0x16;
        desc.size = count * 2;
    } else {
        desc.format = 0x17;
        desc.size = count * 4;
    }
    if (flags & EM_INDEX_BUFFER_DYNAMIC) desc.usage = 0x10000;
    desc.data = data;
    return buffer->create(desc, data, flags);
}

__declspec(noinline) EmResult EmIndexBuffer::Create(const void* data, unsigned int count, unsigned int flags) {
    return createAuto(this, data, count, flags);
}

EmResult EmIndexBuffer::create(const GE::IndexBufferCreationDesc& desc, const void* data, unsigned int flags) {
    GE::EngineLock lock;
    m_data = data;
    m_size = desc.size;
    m_flags = flags;
    releaseBuffer(m_buffer);
    EmResult result = (EmResult)0;
    if (GE::CreateIndexBuffer(desc, &m_buffer, nullptr) != kErrorCode_Success) result = (EmResult)-1;
    return result;
}

void EmIndexBuffer::Release() { resBuffer().m_index_buffers.Push(this); }

void EmIndexBuffer::ReleaseDirect() {
    GE::EngineLock lock;
    releaseBuffer(m_buffer);
}

void EmIndexBuffer::ResetDevice() {
    if (m_flags & EM_INDEX_BUFFER_DYNAMIC) Create(m_data, m_size, m_flags);
}

void EmIndexBuffer::SetIndexBuffer(EmDrawContext* context) {
    GE::IndexBuffer* buffer = m_buffer;
    if (!buffer) return;
    buffer->AddRef();
    unsigned long long* cmd = context->m_ge_device_context.m_device.m_command_list->Allocate(2, 8);
    cmd[0] = (CMD_SET_INDEX_BUFFER << 16) | 2;
    cmd[1] = reinterpret_cast<unsigned long long>(buffer);
}

EmResult EmIndexBuffer::WriteBuffer(const void* data, unsigned int size) {
    if (m_size < size) return (EmResult)-1;
    m_data = data;
    void* dst;
    if (m_buffer->Map(&dst, 0) == kErrorCode_Success) {
        memcpy(dst, data, size);
        unmapBuffer(m_buffer);
    }
    return (EmResult)0;
}

EmIndexBufferMemoryPool* EmIndexBufferMemoryPool::m_pInstance;

EmIndexBufferMemoryPool::EmIndexBufferMemoryPool(unsigned int shift) : m_pool(shift) {}

EmIndexBufferMemoryPool::~EmIndexBufferMemoryPool() {}

EmIndexBufferMemoryPool* EmIndexBufferMemoryPool::GetInstance() { return m_pInstance; }

void EmIndexBufferMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW EmIndexBufferMemoryPool(shift);
}

void EmIndexBufferMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int createAddIB(EmIndexBufferDesc& desc, EmHandlePool<EmIndexBuffer>& pool) {
    unsigned int handle = pool.Add();
    if (handle == (unsigned int)-1) return handle;
    EmIndexBufferQueue* queue = EmIndexBufferQueue::GetInstance();
    switch (queue->m_mode) {
    case 0: {
        EmIndexBuffer* buffer = pool.Find(handle);
        EmResult result;
        if (desc.type == EM_INDEX_BUFFER_ELEMENT_AUTO)
            result = buffer->Create(desc.data, desc.count, desc.flags);
        else
            result = buffer->Create(desc.data, desc.count, desc.type, desc.flags);
        if (result) {
            buffer->Release();
            pool.Remove(handle);
            return (unsigned int)-1;
        }
        break;
    }
    case 1:
        desc.handle = handle;
        queue->Enqueue(desc);
        break;
    }
    return handle;
}

unsigned int EmIndexBufferMemoryPool::CreateAddIB(const void* data, unsigned int count,
                                                  EmIndexBufferElementType type, unsigned int flags) {
    EmIndexBufferDesc desc;
    desc.data = data;
    desc.count = count;
    desc.type = type;
    desc.flags = flags;
    return createAddIB(desc, m_pool);
}

unsigned int EmIndexBufferMemoryPool::CreateAddIB(const void* data, unsigned int count, unsigned int flags) {
    EmIndexBufferDesc desc;
    desc.data = data;
    desc.count = count;
    desc.flags = flags;
    return createAddIB(desc, m_pool);
}

void EmIndexBufferMemoryPool::Remove(unsigned int handle) {
    m_pool.Find(handle)->Release();
    m_pool.Remove(handle);
}

void EmIndexBufferMemoryPool::SafeRemove(unsigned int& handle) {
    if (handle != (unsigned int)-1) {
        Remove(handle);
        handle = (unsigned int)-1;
    }
}

void EmIndexBufferMemoryPool::Release() {
    for (EmIndexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) buffer->Release();
    m_pool.Clear();
}

void EmIndexBufferMemoryPool::ResetDevice() {
    for (EmIndexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) buffer->ResetDevice();
}

void EmIndexBufferMemoryPool::LostDevice() {
    for (EmIndexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) {
    }
}

void EmIndexBufferMemoryPool::SetIndexBuffer(EmDrawContext* context, unsigned int handle) {
    if (!handle) return;
    m_pool.Find(handle)->SetIndexBuffer(context);
}

EmIndexBuffer* EmIndexBufferMemoryPool::GetIndexBuffer(unsigned int handle) {
    if (!handle) return nullptr;
    return m_pool.Find(handle);
}

unsigned int EmIndexBufferMemoryPool::GetByteSize() {
    unsigned int size = 0;
    for (EmIndexBuffer* buffer = m_pool.GetFirst(); buffer; buffer = m_pool.GetNext()) size += buffer->m_size;
    return size;
}

EmIndexBufferQueue::EmIndexBufferQueue() : m_mode(0) {}

EmIndexBufferQueue::~EmIndexBufferQueue() {}

EmIndexBufferQueue* EmIndexBufferQueue::GetInstance() {
    static EmIndexBufferQueue s_instance;
    return &s_instance;
}

void EmIndexBufferQueue::Enqueue(EmIndexBufferDesc& desc) { m_queue.Push(desc); }

void EmIndexBufferQueue::Dequeue(EmIndexBufferDesc& desc) { desc = *m_queue.Pop(); }

void EmIndexBufferQueue::Execute(unsigned int count) {
    unsigned int done = 0;
    while (m_queue.m_count > 0) {
        if (done >= count) break;
        EmIndexBufferDesc desc = *m_queue.PopInline();
        EmIndexBufferMemoryPool* pool = EmIndexBufferMemoryPool::GetInstance();
        EmIndexBuffer* buffer = pool->GetIndexBuffer(desc.handle);
        if (!buffer) continue;
        EmResult result;
        if (desc.type == EM_INDEX_BUFFER_ELEMENT_AUTO)
            result = createAuto(buffer, desc.data, desc.count, desc.flags);
        else
            result = buffer->Create(desc.data, desc.count, desc.type, desc.flags);
        if (result) pool->Remove(desc.handle);
        done += desc.count * 2;
    }
}

}  // namespace Eva
}  // namespace XG
