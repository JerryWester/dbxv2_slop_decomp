#pragma once
#include <string.h>
#include <new>
#include "XG/Heap.h"

namespace XG {
namespace Eva {

// Fixed-capacity pool that hands out runs of T. GUESS: name. The free runs are a
// list sorted by address, and a run that is given back is joined with its
// neighbors.
template <class T>
class EmTracePool {
public:
    struct Block {
        Block() : items(nullptr), count(0), previous(nullptr), next(nullptr) {}

        void Clear() {
            memset(this, 0, sizeof(*this));
        }
        void InsertAfter(Block* other) {
            Block* following = other->next;
            other->next = this;
            previous = other;
            next = following;
            if (following) following->previous = this;
        }
        void Unlink() {
            Block* before = previous;
            Block* after = next;
            if (before) before->next = after;
            if (after) after->previous = before;
            previous = nullptr;
            next = nullptr;
        }

        T* items;            // 0x00
        unsigned int count;  // 0x08
        Block* previous;     // 0x10
        Block* next;         // 0x18
    };

    EmTracePool() : m_memory(nullptr), m_items(nullptr), m_blocks(nullptr), m_block_index(0), m_capacity(0),
                    m_used(0), m_peak(0) {
        m_free_tail.InsertAfter(&m_free_head);
        m_used_tail.InsertAfter(&m_used_head);
    }
    ~EmTracePool() throw() { Release(); }

    __declspec(noinline) void Initialize(unsigned int capacity) {
        Release();
        m_capacity = capacity;
        m_block_index = 0;
        m_used = 0;
        m_peak = 0;
        m_memory = XG_NEW_ALIGNED(16) char[capacity * static_cast<unsigned int>(sizeof(T) + sizeof(Block))];
        m_items = static_cast<T*>(m_memory);
        memset(m_memory, 0, m_capacity * static_cast<unsigned int>(sizeof(T) + sizeof(Block)));
        m_blocks = reinterpret_cast<Block*>(m_items + m_capacity);
        Block* block = &m_blocks[m_block_index++];
        block->items = m_items;
        block->count = m_capacity;
        block->InsertAfter(&m_free_head);
    }

    __declspec(noinline) void Release() noexcept {
        if (m_memory) {
            xgHeapFree(m_memory);
            m_memory = nullptr;
        }
        m_items = nullptr;
        m_blocks = nullptr;
        m_block_index = 0;
        m_capacity = 0;
        m_free_head.Clear();
        m_free_tail.Clear();
        m_used_head.Clear();
        m_used_tail.Clear();
        m_free_tail.InsertAfter(&m_free_head);
        m_used_tail.InsertAfter(&m_used_head);
        m_used = 0;
        m_peak = 0;
    }

    __declspec(noinline) T* Allocate(unsigned int count) { return allocate(count); }
    __declspec(noinline) T* Allocate() { return allocate(1); }

    __declspec(noinline) void Free(T* items) {
        if (!items || m_used == 0) return;
        for (Block* block = m_used_head.next; block != &m_used_tail; block = block->next) {
            if (block->items == items) {
                for (unsigned int i = 0; i < block->count; ++i) items[i].~T();
                release(block);
                return;
            }
        }
    }

    void* m_memory;              // 0x00
    T* m_items;                  // 0x08
    Block* m_blocks;             // 0x10
    unsigned int m_block_index;  // 0x18 where the search for an unused block starts
    Block m_free_head;           // 0x20
    Block m_free_tail;           // 0x40
    Block m_used_head;           // 0x60
    Block m_used_tail;           // 0x80
    unsigned int m_capacity;     // 0xa0
    unsigned int m_used;         // 0xa4
    unsigned int m_peak;         // 0xa8

private:
    __forceinline Block* findBlock() {
        for (unsigned int i = 0; i < m_capacity; ++i) {
            Block* block = &m_blocks[m_block_index];
            if (block->count == 0) return block;
            if (++m_block_index >= m_capacity) m_block_index = 0;
        }
        return nullptr;
    }

    __forceinline T* allocate(unsigned int count) {
        T* result = nullptr;
        for (Block* free = m_free_head.next; free != &m_free_tail; free = free->next) {
            if (free->count >= count) {
                Block* block = findBlock();
                if (!block) return nullptr;
                T* items;
                if (count > 1) {
                    items = new (free->items) T[count];
                } else {
                    items = new (free->items) T;
                }
                block->items = free->items;
                block->count = count;
                block->InsertAfter(m_used_tail.previous);
                m_used += count;
                if (m_peak < m_used) m_peak = m_used;
                if (free->count == count) {
                    free->Unlink();
                    free->Clear();
                } else {
                    free->items += count;
                    free->count -= count;
                }
                result = items;
                break;
            }
        }
        return result;
    }

    // Joins the free run with the one before it when they touch.
    static __forceinline bool join(Block* block) {
        Block* before = block->previous;
        if (before->items && block->items == before->items + before->count) {
            before->count += block->count;
            block->Unlink();
            block->Clear();
            return true;
        }
        return false;
    }

    __forceinline void release(Block* block) {
        m_used -= block->count;
        T* end = block->items + block->count;
        for (Block* free = m_free_head.next; free != &m_free_tail; free = free->next) {
            if (free->items == end) {
                free->items = block->items;
                free->count += block->count;
                block->Unlink();
                block->Clear();
                join(free);
                return;
            }
            if (free->items > end) {
                block->Unlink();
                Block* before = free->previous;
                if (before->items && block->items == before->items + before->count) {
                    before->count += block->count;
                    block->Unlink();
                    block->Clear();
                } else {
                    block->InsertAfter(before);
                }
                return;
            }
        }
    }
};

}  // namespace Eva
}  // namespace XG
