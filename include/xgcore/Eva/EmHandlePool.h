#pragma once
#include <windows.h>
#include "Eva/EmCriticalSection.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

// Handle magic of each pool type (the top byte of its handles).
template <class T>
struct EmHandleMagic {
    enum { value = 0xf8 };
};

// Fixed-capacity object pool addressed by handles: magic << 24 | generation << 20 | slot.
// Add/Remove/Clear do not touch the entries, so every
// instantiation folds to the same code (sub_180010390, sub_180017410, sub_180010640).
template <class T>
class EmHandlePool {
public:
    explicit EmHandlePool(unsigned int shift) : m_magic(EmHandleMagic<T>::value) {
        m_capacity = 1 << shift;
        m_entries = XG_NEW_ALIGNED(16) T[m_capacity];
        m_free = XG_NEW_ALIGNED(16) unsigned int[m_capacity];
        m_generation = XG_NEW_ALIGNED(16) unsigned char[m_capacity];
        m_used = XG_NEW_ALIGNED(16) unsigned char[m_capacity];
        Clear();
    }

    ~EmHandlePool() {
        if (m_entries) {
            delete[] m_entries;
            m_entries = nullptr;
        }
        if (m_free) {
            delete[] m_free;
            m_free = nullptr;
        }
        if (m_generation) {
            delete[] m_generation;
            m_generation = nullptr;
        }
        if (m_used) {
            delete[] m_used;
            m_used = nullptr;
        }
    }

    unsigned int Add();                // sub_180010390
    // Add as LTCG inlined it into some callers.
    __forceinline unsigned int AddInline() {
        EmScopedLock lock(m_cs);
        if (m_count >= m_capacity) return (unsigned int)-1;
        const unsigned int slot = m_free[m_free_head];
        const unsigned int generation = m_generation[slot];
        m_free_head = (m_free_head + 1) & (m_capacity - 1);
        ++m_count;
        m_used[slot] = 1;
        return (((m_magic << 4) | generation) << 20) | slot;
    }
    void Remove(unsigned int handle);  // sub_180017410
    void Clear();                      // sub_180010640

    T* Find(unsigned int handle) const {
        if (GetMagic(handle) != m_magic) return nullptr;
        const unsigned int slot = GetSlot(handle);
        if (m_generation[slot] != GetGeneration(handle)) return nullptr;
        return &m_entries[slot];
    }
    // The same lookup in the form that the accessors of the pools expand to (GetSampler,
    // GetGenericBuffer, GetIndexBuffer) and with them their callers. The game has both
    // forms: Find above stands in EmGenericBufferMemoryPool::CopyStructureCount,
    // createAddIB and EmCanvasPortfolio::Remove. GUESS: name.
    T* Lookup(unsigned int handle) const {
        if (GetMagic(handle) != m_magic) return nullptr;
        if (m_generation[GetSlot(handle)] != GetGeneration(handle)) return nullptr;
        return &m_entries[GetSlot(handle)];
    }

    static unsigned int GetMagic(unsigned int handle) { return handle >> 24; }
    static unsigned int GetGeneration(unsigned int handle) { return (handle >> 20) & 0xf; }
    static unsigned int GetSlot(unsigned int handle) { return handle & 0xfffff; }

    T* GetFirst() {
        m_iter_index = (unsigned int)-1;
        m_iter_count = 0;
        if (m_count == 0) return nullptr;
        unsigned int i = 0;
        while (i < m_capacity && !m_used[i]) ++i;
        if (m_capacity == (unsigned int)-1) return nullptr;
        m_iter_index = i;
        m_iter_count = 1;
        return &m_entries[i];
    }

    T* GetNext() {
        if (m_iter_index == (unsigned int)-1) return nullptr;
        ++m_iter_index;
        if (m_iter_count == m_count) {
            m_iter_index = (unsigned int)-1;
            m_iter_count = 0;
            return nullptr;
        }
        while (m_iter_index < m_capacity && !m_used[m_iter_index]) ++m_iter_index;
        if (m_iter_index == m_capacity) {
            m_iter_index = (unsigned int)-1;
            m_iter_count = 0;
            return nullptr;
        }
        ++m_iter_count;
        return &m_entries[m_iter_index];
    }

    T* m_entries;                // 0x00
    unsigned int* m_free;        // 0x08 ring of free slots
    unsigned char* m_generation; // 0x10
    unsigned char* m_used;       // 0x18
    unsigned int m_capacity;     // 0x20
    unsigned int m_count;        // 0x24
    unsigned int m_magic;        // 0x28
    unsigned int m_iter_index;   // 0x2c
    unsigned int m_iter_count;   // 0x30
    unsigned int m_free_head;    // 0x34
    unsigned int m_free_tail;    // 0x38
    EmCriticalSection m_cs{0};   // 0x40

private:
    EmHandlePool(const EmHandlePool&);
    EmHandlePool& operator=(const EmHandlePool&);
};

// Ring of T guarded by a critical section; grows by doubling when full.
template <class T>
class EmRingQueue {
public:
    __declspec(noinline) EmRingQueue() { Reset(1024); }
    __forceinline void Reset(unsigned int capacity) {
        InitializeCriticalSectionAndSpinCount(&m_cs, 0);
        m_data = XG_NEW_ALIGNED(16) T[capacity];
        m_capacity = capacity;
        m_count = 0;
        m_head = capacity - 1;
        m_tail = 0;
        m_pow2 = (capacity & (capacity - 1)) == 0;
    }
    ~EmRingQueue() {
        if (m_data) xgHeapFree(m_data);
        DeleteCriticalSection(&m_cs);
    }

    void Grow(unsigned int capacity);           // sub_18009e0d0 (IB)
    __declspec(noinline) void Push(const T& item) {
        EmScopedLock lock(m_cs);
        if (m_count == m_capacity) Grow(m_capacity * 2);
        m_data[m_tail] = item;
        if (m_pow2)
            m_tail = (m_tail + 1) & (m_capacity - 1);
        else
            m_tail = (m_tail + 1) % m_capacity;
        ++m_count;
    }
    __declspec(noinline) T* Pop() {
        EmScopedLock lock(m_cs);
        T* item;
        if (m_count == 0) {
            item = m_data;
        } else {
            if (m_pow2)
                m_head = (m_head + 1) & (m_capacity - 1);
            else
                m_head = (m_head + 1) % m_capacity;
            --m_count;
            item = &m_data[m_head];
        }
        return item;
    }
    void Clear() {
        m_count = 0;
        m_head = m_capacity - 1;
        m_tail = 0;
    }
    __forceinline T* PopInline() {
        EmScopedLock lock(m_cs);
        if (m_count == 0) return m_data;
        if (m_pow2)
            m_head = (m_head + 1) & (m_capacity - 1);
        else
            m_head = (m_head + 1) % m_capacity;
        --m_count;
        return &m_data[m_head];
    }

    T* m_data;                // 0x00
    unsigned int m_capacity;  // 0x08
    unsigned int m_count;     // 0x0c
    unsigned int m_head;      // 0x10
    unsigned int m_tail;      // 0x14
    int m_pow2;               // 0x18
    CRITICAL_SECTION m_cs;    // 0x20

private:
    EmRingQueue(const EmRingQueue&);
    EmRingQueue& operator=(const EmRingQueue&);
};

}  // namespace Eva
}  // namespace XG
