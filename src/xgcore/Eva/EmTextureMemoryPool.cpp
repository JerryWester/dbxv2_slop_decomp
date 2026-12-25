#include <new>
#include <string.h>
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"

namespace XG {
namespace Eva {

// Doubling growth of EmRingQueue; the IB/VB queues share the same shape (sub_18009e0d0).
template <class T>
void EmRingQueue<T>::Grow(unsigned int capacity) {
    T* data = XG_NEW_ALIGNED(16) T[capacity];
    unsigned int old_capacity = m_capacity;
    m_capacity = capacity;
    m_count = m_count < capacity ? m_count : capacity;
    unsigned int start;
    if (m_pow2)
        start = (m_head + 1) & (old_capacity - 1);
    else
        start = (m_head + 1) % old_capacity;
    int tail = (int)m_tail;
    if (tail > (int)start) {
        int count = tail - (int)start;
        if (count > (int)capacity) count = (int)capacity;
        memcpy(data, &m_data[(int)start], count * sizeof(T));
    } else {
        int first = (int)(old_capacity - start);
        if (first > (int)capacity) first = (int)capacity;
        int left = (int)capacity - first;
        if (tail > left) tail = left;
        if (first > 0) memcpy(data, &m_data[(int)start], first * sizeof(T));
        if (tail > 0) memcpy(&data[first], m_data, tail * sizeof(T));
    }
    delete[] m_data;
    m_data = data;
    m_pow2 = (m_capacity & (m_capacity - 1)) == 0 || m_capacity == 0;
    m_head = m_capacity - 1;
    if (m_pow2)
        m_tail = m_count & (m_capacity - 1);
    else
        m_tail = m_count % m_capacity;
}

// EmTexture creation ---------------------------------------------------------

EmTexture* EmTexture::instantiate(const EmTextureDesc& desc) {
    EmTextureMemoryPool* pool = EmTextureMemoryPool::m_pInstance;
    unsigned int handle = pool->m_pool.Add();
    EmTexture* texture = new (pool->m_pool.Find(handle)) EmTexture(handle);
    pool->m_pool.Find(handle)->texture = texture;
    EmTextureQueue* queue = EmTextureQueue::GetInstance();
    if (queue->m_mode == 1 || (desc.flags & 8)) {
        EmTextureDesc queued = desc;
        queued.texture = texture;
        queue->m_queue.Push(queued);
        return texture;
    }
    if (texture->Create(desc)) {
        texture->Release();
        if (texture) texture->~EmTexture();
        return nullptr;
    }
    return texture;
}

EmTexture* EmTexture::instantiate(const EmTextureExplicitDesc& desc) {
    EmTextureMemoryPool* pool = EmTextureMemoryPool::m_pInstance;
    unsigned int handle = pool->m_pool.Add();
    EmTexture* texture = new (pool->m_pool.Find(handle)) EmTexture(handle);
    pool->m_pool.Find(handle)->texture = texture;
    EmTextureQueue* queue = EmTextureQueue::GetInstance();
    if (queue->m_mode == 1 || (desc.flags & 8)) {
        EmTextureExplicitDesc queued = desc;
        queued.texture = texture;
        queue->m_explicit_queue.Push(queued);
        return texture;
    }
    if (texture->Create(desc)) {
        texture->Release();
        if (texture) texture->~EmTexture();
        return nullptr;
    }
    return texture;
}

EmTexture* EmTexture::Instantiate(const EmTextureDesc& desc) { return instantiate(desc); }

EmTexture* EmTexture::Instantiate(const EmTextureExplicitDesc& desc) { return instantiate(desc); }

EmTexture* EmTexture::Instantiate(const void* data, unsigned int size, unsigned int flags) {
    EmTextureDesc desc;
    desc.data = data;
    desc.size = size;
    desc.flags = flags;
    return instantiate(desc);
}

EmTexture* EmTexture::Instantiate(const void* data, unsigned int size, int unk, unsigned int flags) {
    EmTextureDesc desc;
    desc.data = data;
    desc.size = size;
    desc.flags = flags;
    desc.unk0c = unk;
    return instantiate(desc);
}

// This instantiation clears the handle arrays directly in its constructor.
// Other pool instantiations keep their separate Clear call.
template <>
EmHandlePool<EmTextureEntry>::EmHandlePool(unsigned int shift)
    : m_magic(EmHandleMagic<EmTextureEntry>::value) {
    m_capacity = 1 << shift;
    m_entries = XG_NEW_ALIGNED(16) EmTextureEntry[m_capacity];
    m_free = XG_NEW_ALIGNED(16) unsigned int[m_capacity];
    m_generation = XG_NEW_ALIGNED(16) unsigned char[m_capacity];
    m_used = XG_NEW_ALIGNED(16) unsigned char[m_capacity];
    m_count = 0;
    m_free_head = 0;
    m_free_tail = 0;
    m_iter_index = (unsigned int)-1;
    m_iter_count = 0;
    memset(m_generation, 0, m_capacity);
    memset(m_used, 0, m_capacity);
    for (unsigned int i = 0; i < m_capacity; ++i) m_free[i] = i;
}

// EmTextureMemoryPool --------------------------------------------------------

EmTextureMemoryPool* EmTextureMemoryPool::m_pInstance;

EmTextureMemoryPool::EmTextureMemoryPool(unsigned int shift) : m_pool(shift) {}

EmTextureMemoryPool::~EmTextureMemoryPool() {}

EmTextureMemoryPool* EmTextureMemoryPool::GetInstance() { return m_pInstance; }

void EmTextureMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance) m_pInstance = XG_NEW_ALIGNED(16) EmTextureMemoryPool(shift);
}

void EmTextureMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmTextureMemoryPool::Alloc() { return m_pool.Add(); }

void EmTextureMemoryPool::Free(unsigned int handle) { m_pool.Remove(handle); }

const EmTexture* EmTextureMemoryPool::GetTexture(unsigned int handle) const { return m_pool.Find(handle)->texture; }

unsigned int EmTextureMemoryPool::GetByteSize() {
    unsigned int size = 0;
    for (EmTextureEntry* entry = m_pool.GetFirst(); entry; entry = m_pool.GetNext()) {
        if (EmTexture* texture = entry->texture) size += texture->GetByteSize();
    }
    return size;
}

void EmTextureMemoryPool::SetTexture(unsigned int handle, EmTexture* texture) {
    m_pool.Find(handle)->texture = texture;
}

unsigned char* EmTextureMemoryPool::GetBuffer(unsigned int handle) {
    return reinterpret_cast<unsigned char*>(m_pool.Find(handle));
}

// EmTextureQueue -------------------------------------------------------------

EmTextureQueue::EmTextureQueue() : m_mode(0) {}

EmTextureQueue::~EmTextureQueue() {}

EmTextureQueue* EmTextureQueue::GetInstance() {
    static EmTextureQueue s_instance;
    return &s_instance;
}

EmTextureQueue* EmTextureQueue::Instantiate(const char*, int, const char*) { return GetInstance(); }

void EmTextureQueue::Enqueue(EmTextureDesc& desc) { m_queue.Push(desc); }

void EmTextureQueue::Enqueue(EmTextureExplicitDesc& desc) { m_explicit_queue.Push(desc); }

void EmTextureQueue::Dequeue(EmTextureDesc& desc) { desc = *m_queue.Pop(); }

void EmTextureQueue::Dequeue(EmTextureExplicitDesc& desc) { desc = *m_explicit_queue.Pop(); }

void EmTextureQueue::SetCreateMode(EmTextureCreateMode mode) { m_mode = mode; }

EmResult EmTextureQueue::Execute(unsigned int bytes) {
    unsigned int done = 0;
    while (m_queue.m_count > 0 && done < bytes) {
        EmTextureDesc desc = *m_queue.PopInline();
        EmTexture* texture = desc.texture;
        EmResult result = texture->Create(desc);
        if (result) {
            texture->Release();
            if (texture) texture->~EmTexture();
            return result;
        }
        done += desc.size;
    }
    while (m_explicit_queue.m_count > 0 && done < bytes) {
        EmTextureExplicitDesc desc = *m_explicit_queue.PopInline();
        EmTexture* texture = desc.texture;
        EmResult result = texture->Create(desc);
        if (result) {
            texture->Release();
            if (texture) texture->~EmTexture();
            return result;
        }
        done += texture->GetByteSize();
    }
    return (EmResult)0;
}

int EmTextureQueue::IsComplete() const { return m_queue.m_count == 0 && m_explicit_queue.m_count == 0; }

void EmTextureQueue::Clear() {
    m_queue.m_count = 0;
    m_queue.m_tail = 0;
    m_queue.m_head = m_queue.m_capacity - 1;
    m_explicit_queue.m_count = 0;
    m_explicit_queue.m_tail = 0;
    m_explicit_queue.m_head = m_explicit_queue.m_capacity - 1;
}

// EmCommonTexture ------------------------------------------------------------

EmTextureContainer* EmCommonTexture::GetInstance() {
    static EmTextureContainer s_instance(nullptr);
    return &s_instance;
}

void EmCommonTexture::Finalize() { GetInstance()->Release(); }

}  // namespace Eva
}  // namespace XG
