#pragma once
// GE heap: hands out HeapBlocks over one address range. Main heaps own a
// system-memory buffer; local heaps only manage offsets.
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "GE/HeapBlock.h"

namespace XG {
namespace GE {

enum HeapSeek : int {
    kHeapSeek_Low = 0,   // GUESS name: first fit from the lowest offset
    kHeapSeek_High = 1,  // GUESS name: first fit from the highest offset
};

struct HeapDesc {
    HeapDesc() : type(0), size(0), max_blocks(0) {}

    int type;                     // 0x00  0 = local, 1 = main (reported as HeapUsage)
    unsigned __int64 size;        // 0x08  bytes
    unsigned __int64 max_blocks;  // 0x10  free and used blocks together
};

struct HeapInfo {
    unsigned __int64 size;         // 0x00
    unsigned __int64 used_size;    // 0x08
    unsigned __int64 max_blocks;   // 0x10
    unsigned __int64 used_blocks;  // 0x18
    void* buffer;                  // 0x20  null for a local heap
};

// Cursor and result of HeapWalk.
struct HeapEntry {
    unsigned int index;        // 0x00  next block to report
    int used;                  // 0x04
    unsigned __int64 size;     // 0x08
    unsigned __int64 address;  // 0x10
    const char* name;          // 0x18  GUESS: always cleared in this build
    int line;                  // 0x20  GUESS: always cleared in this build
};

// Ring buffer of unused block records. capacity must be a power of two.
class HeapBlockPool {
public:
    HeapBlockPool() : m_capacity(0), m_read(0), m_write(0), m_used(0), m_blocks(nullptr), m_ring(nullptr) {}

    ErrorCode Initialize(unsigned __int64 capacity);
    void Finalize();

    HeapBlock* Acquire() {
        if (m_used < m_capacity) {
            ++m_used;
            unsigned __int64 slot = m_read++ & (m_capacity - 1);
            return m_ring[slot];
        }
        return nullptr;
    }
    void Release(HeapBlock* block) {
        --m_used;
        unsigned __int64 slot = m_write++ & (m_capacity - 1);
        m_ring[slot] = block;
    }
    HeapBlock* GetAt(unsigned __int64 index) const { return index < m_capacity ? &m_blocks[index] : nullptr; }

private:
    unsigned __int64 m_capacity;  // 0x00
    unsigned __int64 m_read;      // 0x08
    unsigned __int64 m_write;     // 0x10
    unsigned __int64 m_used;      // 0x18
    HeapBlock* m_blocks;          // 0x20
    HeapBlock** m_ring;           // 0x28
};

// Block list ordered by offset; free blocks have a positive size and used
// blocks a negative one.
class HeapArena {
public:
    HeapArena() : m_head(nullptr), m_tail(nullptr), m_base(nullptr), m_size(0), m_used_size(0), m_used_blocks(0) {}
    ~HeapArena() {}

    ErrorCode Initialize(void* base, unsigned __int64 size, unsigned __int64 max_blocks);
    void Finalize();
    HeapBlock* AllocLow(__int64 size, unsigned __int64 align);
    HeapBlock* AllocHigh(__int64 size, unsigned __int64 align);
    void Free(HeapBlock* block);

    HeapBlock* Alloc(unsigned __int64 size, unsigned __int64 align, HeapSeek seek) {
        size = (size - 1 + align) & ~(align - 1);
        HeapBlock* block = nullptr;
        switch (seek) {
        case kHeapSeek_Low:
            block = AllocLow(size, align);
            break;
        case kHeapSeek_High:
            block = AllocHigh(size, align);
            break;
        }
        if (block) {
            ++m_used_blocks;
            m_used_size += size;
        }
        return block;
    }
    void Release(HeapBlock* block) {
        m_used_size += block->m_size;
        --m_used_blocks;
        Free(block);
    }

    int Walk(HeapEntry& entry) const;
    unsigned __int64 GetUsedSize() const { return m_used_size; }
    unsigned __int64 GetUsedBlocks() const { return m_used_blocks; }

private:
    HeapBlock* Take(HeapBlock* block, unsigned __int64 address);

    HeapBlockPool m_pool;            // 0x00
    HeapBlock* m_head;               // 0x30
    HeapBlock* m_tail;               // 0x38
    void* m_base;                    // 0x40
    unsigned __int64 m_size;         // 0x48
    unsigned __int64 m_used_size;    // 0x50
    unsigned __int64 m_used_blocks;  // 0x58
};

// Backing memory of a heap: a 64 KiB aligned buffer for a main heap.
class HeapMemory {
public:
    explicit HeapMemory(const HeapDesc& desc);
    ~HeapMemory();

    void* GetBuffer() const { return m_buffer; }

private:
    const HeapDesc* m_desc;  // 0x00
    void* m_buffer;          // 0x08
};

class Heap {
public:
    Heap();
    virtual ~Heap();

    ErrorCode Initialize(const HeapDesc& desc);
    void Finalize();
    HeapBlock* Alloc(unsigned __int64 size, unsigned __int64 align, HeapSeek seek);
    void Free(HeapBlock* block);
    void Query(HeapInfo& info);
    int Walk(HeapEntry& entry) const;
    void Lock();
    void Unlock();

    HeapUsage GetUsage() const { return static_cast<HeapUsage>(m_desc.type); }

private:
    HeapDesc m_desc;                      // 0x08
    HeapArena* m_arena;                   // 0x20
    alignas(8) unsigned char m_cs[0x28];  // 0x28  CRITICAL_SECTION
    HeapMemory* m_memory;                 // 0x50
};

XGCORE_API Heap* HeapCreate(const HeapDesc& desc);
// The trailing name and line arguments are unused in this build.
XGCORE_API HeapBlock* HeapAlloc(Heap* heap, unsigned __int64 align, unsigned __int64 size, HeapSeek seek,
                                const char* name, int line);
XGCORE_API void HeapFree(Heap* heap, HeapBlock* block);
XGCORE_API void HeapLock(Heap* heap);
XGCORE_API void HeapUnlock(Heap* heap);
XGCORE_API void HeapQuery(Heap* heap, HeapInfo& info);
XGCORE_API int HeapWalk(Heap* heap, HeapEntry& entry);  // nonzero at the end

// Allocate from the default local (VMalloc) or main (Malloc) heap.
XGCORE_API HeapBlock* VMalloc(unsigned __int64 align, unsigned __int64 size, HeapSeek seek, const char* name,
                              int line);
XGCORE_API HeapBlock* Malloc(unsigned __int64 align, unsigned __int64 size, HeapSeek seek, const char* name,
                             int line);
XGCORE_API void Free(HeapBlock* block);

}  // namespace GE
}  // namespace XG
