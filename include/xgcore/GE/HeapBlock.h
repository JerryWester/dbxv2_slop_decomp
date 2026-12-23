#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE {

enum HeapUsage : int;
class Heap;
struct HeapBlock;
XGCORE_API void Free(HeapBlock* block);

// One range of a GE heap, allocated or free; records live in the heap's block pool.
struct XGCORE_API HeapBlock {
    HeapBlock& operator=(const HeapBlock& other) = default;
    HeapBlock& operator=(HeapBlock&& other) = default;
    unsigned __int64 GetSize() const;
    HeapUsage GetUsage() const;

    // Declaration-only exports folded with another TU's pointer getter.
    unsigned __int64 GetAddress() const;
    void* GetBuffer() const;

private:
    friend class Heap;
    friend class HeapArena;
    friend class CmdPool;  // GUESS: reads the address; link-time inlining of GetAddress looks the same
    friend void Free(HeapBlock* block);

    // Both exported getter types refer to this same offset.
    union {
        unsigned __int64 m_address;  // 0x00
        void* m_buffer;
    };
    __int64 m_size;             // 0x08  negative while the block is allocated
    unsigned __int64 m_offset;  // 0x10  start of the range, before alignment
    HeapBlock* m_prev;          // 0x18  neighbours in offset order
    HeapBlock* m_next;          // 0x20
    Heap* m_heap;               // 0x28  owner, set by Heap::Alloc
};

}  // namespace GE
}  // namespace XG
