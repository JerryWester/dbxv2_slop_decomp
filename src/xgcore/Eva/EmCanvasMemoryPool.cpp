#include "Eva/EmCanvas.h"

namespace XG {
namespace Eva {

EmCanvasMemoryPool* EmCanvasMemoryPool::m_pInstance;

EmCanvasMemoryPool::EmCanvasMemoryPool(unsigned int shift) : m_pool(shift) {
    m_magic = EmHandleMagic<EmCanvasNode>::value;
    m_head = nullptr;
    m_tail = nullptr;
    m_iter = nullptr;
}

EmCanvasMemoryPool::~EmCanvasMemoryPool() {}

EmCanvasMemoryPool* EmCanvasMemoryPool::GetInstance() {
    return m_pInstance;
}

void EmCanvasMemoryPool::Initialize(unsigned int shift) {
    if (!m_pInstance)
        m_pInstance = XG_NEW_ALIGNED(16) EmCanvasMemoryPool(shift);
}

void EmCanvasMemoryPool::Finalize() {
    if (m_pInstance) {
        delete m_pInstance;
        m_pInstance = nullptr;
    }
}

unsigned int EmCanvasMemoryPool::Alloc() {
    return allocCanvas();
}

void EmCanvasMemoryPool::Free(unsigned int handle) {
    freeCanvas(handle);
}

unsigned int EmCanvasMemoryPool::allocCanvas() {
    unsigned int handle = m_pool.Add();
    if (handle != static_cast<unsigned int>(-1)) {
        EmCanvasNode* node = m_pool.Find(handle);
        node->next = nullptr;
        if (!m_head) {
            node->prev = nullptr;
            m_head = node;
        } else {
            node->prev = m_tail;
            m_tail->next = node;
        }
        m_tail = node;
    }
    return handle;
}

void EmCanvasMemoryPool::freeCanvas(unsigned int handle) {
    const unsigned int magic = handle >> 24;
    if (magic != m_magic || !m_pool.m_count)
        return;

    EmCanvasNode* entry = m_pool.Find(handle);
    for (EmCanvasNode* node = m_head; node; node = node->next) {
        if (node != entry)
            continue;
        if (node->prev)
            node->prev->next = node->next;
        else
            m_head = node->next;
        if (node->next)
            node->next->prev = node->prev;
        else
            m_tail = node->prev;
        if (m_head)
            m_head->prev = nullptr;
        if (m_tail)
            m_tail->next = nullptr;
        break;
    }

    m_pool.m_cs.Enter();
    if (magic == m_pool.m_magic && m_pool.m_count) {
        unsigned int slot = handle & 0xfffff;
        unsigned int generation = (handle >> 20) & 0xf;
        if (m_pool.m_generation[slot] == generation) {
            m_pool.m_used[slot] = 0;
            m_pool.m_generation[slot] = (generation + 1) & 0xf;
            m_pool.m_free[m_pool.m_free_tail] = slot;
            m_pool.m_free_tail = (m_pool.m_free_tail + 1) & (m_pool.m_capacity - 1);
            --m_pool.m_count;
        }
    }
    m_pool.m_cs.Leave();
}

}  // namespace Eva
}  // namespace XG
