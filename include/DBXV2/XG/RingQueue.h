#pragma once
#include <string.h>
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {

// Ring of T guarded by a monitor; grows by doubling when full. GUESS: name. The
// layout and algorithms are those of xgcore's Eva::EmRingQueue.
template <class T>
class RingQueue {
public:
    enum { kDefaultCapacity = 32 };

    __forceinline explicit RingQueue(unsigned int capacity = kDefaultCapacity) {
        m_data = XG_NEW T[capacity];
        m_capacity = capacity;
        m_count = 0;
        m_head = capacity - 1;
        m_tail = 0;
        m_pow2 = (capacity & (capacity - 1)) == 0;
    }
    ~RingQueue() {
        if (m_data) {
            HeapFree(m_data);
        }
    }

    unsigned int GetCapacity() const { return m_capacity; }
    unsigned int GetCount() const { return m_count; }

    void Grow(unsigned int capacity) {
        T* data = XG_NEW T[capacity];
        unsigned int old_capacity = m_capacity;
        m_capacity = capacity;
        unsigned int new_count = m_count;
        if (new_count >= capacity) {
            new_count = capacity;
        }
        m_count = new_count;
        unsigned int start;
        if (m_pow2) {
            start = (m_head + 1) & (old_capacity - 1);
        } else {
            start = (m_head + 1) % old_capacity;
        }
        int tail = static_cast<int>(m_tail);
        if (tail <= static_cast<int>(start)) {
            // The entries wrap around the end.
            int first = Min(static_cast<int>(old_capacity - start), static_cast<int>(capacity));
            int second = Min(tail, static_cast<int>(capacity) - first);
            if (first > 0) {
                Copy(data, &m_data[static_cast<int>(start)], first);
            }
            if (second > 0) {
                Copy(&data[first], m_data, second);
            }
        } else {
            int count = tail - static_cast<int>(start);
            Copy(data, &m_data[static_cast<int>(start)],
                 count >= static_cast<int>(capacity) ? static_cast<int>(capacity) : count);
        }
        delete[] m_data;
        m_data = data;
        m_pow2 = (m_capacity & (m_capacity - 1)) == 0 || m_capacity == 0;
        m_head = m_capacity - 1;
        m_tail = Wrap(m_count);
    }

    void Clear() {
        m_count = 0;
        m_head = m_capacity - 1;
        m_tail = 0;
    }

    void Push(const T& item) {
        MonitorLock lock(m_monitor);
        if (m_count == m_capacity) {
            Grow(m_capacity * 2);
        }
        m_data[m_tail] = item;
        if (m_pow2) {
            m_tail = (m_tail + 1) & (m_capacity - 1);
        } else {
            m_tail = (m_tail + 1) % m_capacity;
        }
        ++m_count;
    }

    // Retail's push for pointer entries (0x1401fdba0) takes the entry by value.
    // Declaration only: the body is shared and not reviewed. GUESS: name.
    void PushValue(T item);

    // The first storage slot when the queue is empty, as in xgcore.
    T* Pop() {
        MonitorLock lock(m_monitor);
        if (m_count == 0) {
            return m_data;
        }
        if (m_pow2) {
            m_head = (m_head + 1) & (m_capacity - 1);
        } else {
            m_head = (m_head + 1) % m_capacity;
        }
        --m_count;
        return &m_data[m_head];
    }

    // The entry at a position counted from the oldest one.
    T& At(unsigned int position) {
        unsigned int index = m_head + 1 + position;
        return m_data[Wrap(index)];
    }

    // The entry at a position whose index is computed in each branch, as in
    // Push and Pop (seen in MatchingLobby::NetworkManager::AddEvent).
    __forceinline T& Entry(unsigned int position) {
        unsigned int index;
        if (m_pow2) {
            index = (m_head + 1 + position) & (m_capacity - 1);
        } else {
            index = (m_head + 1 + position) % m_capacity;
        }
        return m_data[index];
    }

private:
    static const unsigned int& Min2(const unsigned int& a, const unsigned int& b) { return b < a ? b : a; }
    static void Copy(T* to, const T* from, int count) { memcpy(to, from, count * sizeof(T)); }
    template <class N>
    static N Min(N a, N b) {
        return a < b ? a : b;
    }

    unsigned int Wrap(const unsigned int& index) const {
        if (m_pow2) {
            return index & (m_capacity - 1);
        }
        return index % m_capacity;
    }

    T* m_data;                // +0x00
    unsigned int m_capacity;  // +0x08
    unsigned int m_count;     // +0x0c
    unsigned int m_head;      // +0x10: last entry taken out
    unsigned int m_tail;      // +0x14: next free entry
    int m_pow2;               // +0x18: the capacity is a power of two
    Monitor m_monitor;        // +0x20
};

}  // namespace XG
