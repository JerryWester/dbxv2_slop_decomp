#include <string.h>
#include "Eva/EmCanvas.h"
#include "Eva/EmConstantBuffer.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

// The members of the pool and ring templates that do not touch their entries.
// Every instantiation folds to one copy, which lies behind the unit that the
// linker saw first: Eva/EmCanvasMemoryPool for Add and Clear,
// Eva/EmConstantBuffer for Remove and Push. The instantiations of these units
// stand for all others.
namespace XG {
namespace Eva {

template <class T>
unsigned int EmHandlePool<T>::Add() {
    EmScopedLock lock(m_cs);
    if (m_count >= m_capacity) return (unsigned int)-1;
    const unsigned int slot = m_free[m_free_head];
    const unsigned int generation = m_generation[slot];
    m_free_head = (m_free_head + 1) & (m_capacity - 1);
    ++m_count;
    m_used[slot] = 1;
    return (((m_magic << 4) | generation) << 20) | slot;
}

template <class T>
void EmHandlePool<T>::Remove(unsigned int handle) {
    EmScopedLock lock(m_cs);
    if ((handle >> 24) != m_magic || m_count == 0) return;
    const unsigned int slot = handle & 0xfffff;
    const unsigned char current = m_generation[slot];
    unsigned int generation = (handle >> 20) & 0xf;
    if (current != generation) return;
    generation = (generation + 1) & 0xf;
    m_used[slot] = 0;
    m_generation[slot] = static_cast<unsigned char>(generation);
    m_free[m_free_tail] = slot;
    m_free_tail = (m_free_tail + 1) & (m_capacity - 1);
    --m_count;
}

template <class T>
void EmHandlePool<T>::Clear() {
    m_count = 0;
    m_free_head = 0;
    m_free_tail = 0;
    m_iter_count = 0;
    m_iter_index = (unsigned int)-1;
    memset(m_generation, 0, m_capacity);
    memset(m_used, 0, m_capacity);
    for (unsigned int i = 0; i < m_capacity; ++i) m_free[i] = i;
}

template <class T>
void EmResQueue<T>::Push(T* item) {
    CRITICAL_SECTION* cs = reinterpret_cast<CRITICAL_SECTION*>(m_cs);
    EnterCriticalSection(cs);
    if (m_count == m_capacity) Grow(m_capacity * 2);
    m_data[m_tail] = item;
    if (m_pow2)
        m_tail = (m_tail + 1) & (m_capacity - 1);
    else
        m_tail = (m_tail + 1) % m_capacity;
    ++m_count;
    LeaveCriticalSection(cs);
}

template unsigned int EmHandlePool<EmCanvasNode>::Add();
template void EmHandlePool<EmCanvasNode>::Clear();
template void EmHandlePool<EmConstantBuffer>::Remove(unsigned int handle);
template void EmResQueue<EmConstantBuffer>::Push(EmConstantBuffer* item);

}  // namespace Eva
}  // namespace XG
