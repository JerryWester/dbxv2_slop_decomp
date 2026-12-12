// XG::GE heaps: the block allocator, its exported API and the static
// local/main default heap handles.
#include "GE/DefaultHeap.h"
#include "XG/Heap.h"
#include <string.h>
#include <windows.h>

// NON_MATCHING:
// - HeapBlockPool::Initialize, HeapArena::Finalize, Heap::Initialize, Finalize
//   and ~Heap, HeapCreate: retail LTCG omits the unused g_heap receiver load in
//   rcx (#267).
// - HeapArena::AllocHigh: same instructions, but the block cursor is in rax
//   instead of rdx.
// - VMalloc, Malloc: retail keeps the frame of an inlined six-argument HeapAlloc
//   call but drops its unused name/line stores; here the call is a tail jump.

namespace XG {
namespace GE {

namespace {

class ScopedCS {
public:
    explicit ScopedCS(void* cs) : m_cs(static_cast<CRITICAL_SECTION*>(cs)) { EnterCriticalSection(m_cs); }
    ~ScopedCS() { LeaveCriticalSection(m_cs); }

private:
    CRITICAL_SECTION* m_cs;
};

Heap* s_local_handle = nullptr;
Heap* s_main_handle = nullptr;

}  // namespace

ErrorCode HeapBlockPool::Initialize(unsigned __int64 capacity) {
    m_capacity = capacity;
    m_read = 0;
    m_write = 0;
    m_used = 0;
    m_blocks = XG_NEW HeapBlock[m_capacity];
    m_ring = XG_NEW HeapBlock*[m_capacity];
    if (!m_blocks) return kErrorCode_Failed;
    if (!m_ring) {
        delete[] m_blocks;
        return kErrorCode_Failed;
    }
    memset(m_blocks, 0, m_capacity * sizeof(HeapBlock));
    for (unsigned __int64 i = 0; i < m_capacity; ++i) {
        m_ring[i] = &m_blocks[i];
    }
    return kErrorCode_Success;
}

void HeapBlockPool::Finalize() {
    XG_SAFE_DELETE_ARRAY(m_blocks);
    XG_SAFE_DELETE_ARRAY(m_ring);
}

ErrorCode HeapArena::Initialize(void* base, unsigned __int64 size, unsigned __int64 max_blocks) {
    ErrorCode err = m_pool.Initialize(max_blocks);
    if (err != kErrorCode_Success) return err;
    m_base = base;
    m_size = size;
    HeapBlock* block = m_pool.Acquire();
    if (!block) return kErrorCode_Failed;
    block->m_size = size;
    block->m_offset = reinterpret_cast<unsigned __int64>(m_base);
    block->m_address = reinterpret_cast<unsigned __int64>(m_base);
    block->m_prev = nullptr;
    block->m_next = nullptr;
    m_head = block;
    m_tail = block;
    m_used_size = 0;
    m_used_blocks = 0;
    return kErrorCode_Success;
}

void HeapArena::Finalize() {
    m_pool.Release(m_head);
    m_pool.Finalize();
    m_head = nullptr;
    m_tail = nullptr;
}

HeapBlock* HeapArena::AllocLow(__int64 size, unsigned __int64 align) {
    for (HeapBlock* block = m_head; block; block = block->m_next) {
        if (size <= block->m_size) {
            unsigned __int64 address = (align - 1 + block->m_offset) & ~(align - 1);
            __int64 need = address - block->m_offset + size;
            if (need == block->m_size) {
                return Take(block, address);
            }
            if (need < block->m_size) {
                HeapBlock* result;
                HeapBlock* rest = m_pool.Acquire();
                if (rest) {
                    rest->m_size = -need;
                    block->m_size -= need;
                    rest->m_offset = block->m_offset;
                    rest->m_address = address;
                    block->m_offset += need;
                    if (!block->m_prev) m_head = block;
                    result = rest;
                } else {
                    result = nullptr;
                }
                return result;
            }
        }
    }
    return nullptr;
}

HeapBlock* HeapArena::AllocHigh(__int64 size, unsigned __int64 align) {
    for (HeapBlock* block = m_tail; block; block = block->m_prev) {
        if (size <= block->m_size) {
            unsigned __int64 start = block->m_offset - size + block->m_size;
            unsigned __int64 slack = ((align - 1 + start) & ~(align - 1)) - start;
            __int64 need = (slack ? align - slack : 0) + size;
            unsigned __int64 address = (align - 1 + block->m_offset) & ~(align - 1);
            if (need == block->m_size && address == block->m_offset) {
                return Take(block, address);
            }
            if (need < block->m_size) {
                HeapBlock* result;
                HeapBlock* rest = m_pool.Acquire();
                if (rest) {
                    rest->m_size = -need;
                    block->m_size -= need;
                    rest->m_offset = block->m_size + block->m_offset;
                    rest->m_address = (align - 1 + rest->m_offset) & ~(align - 1);
                    if (!block->m_next) m_tail = block;
                    result = rest;
                } else {
                    result = nullptr;
                }
                return result;
            }
        }
    }
    return nullptr;
}

// Hands out a whole free block. noinline: the original keeps the two tail calls.
__declspec(noinline) HeapBlock* HeapArena::Take(HeapBlock* block, unsigned __int64 address) {
    if (block->m_prev) block->m_prev->m_next = block->m_next;
    if (block->m_next) block->m_next->m_prev = block->m_prev;
    if (m_head == block && block->m_next) m_head = block->m_next;
    if (m_tail == block && block->m_prev) m_tail = block->m_prev;
    block->m_address = address;
    block->m_size = -block->m_size;
    return block;
}

// Puts a block back in offset order and merges it with free neighbours.
void HeapArena::Free(HeapBlock* block) {
    block->m_size = -block->m_size;
    HeapBlock* cur = m_head;
    if (!cur) {
        block->m_prev = nullptr;
        block->m_next = nullptr;
        m_head = block;
        m_tail = block;
    } else {
        do {
            if (block->m_offset < cur->m_offset) {
                block->m_prev = cur->m_prev;
                block->m_next = cur;
                if (cur->m_prev) {
                    cur->m_prev->m_next = block;
                } else {
                    m_head = block;
                }
                cur->m_prev = block;
                break;
            }
            if (!cur->m_next) {
                block->m_prev = cur;
                block->m_next = nullptr;
                cur->m_next = block;
                m_tail = block;
                break;
            }
            cur = cur->m_next;
        } while (cur);
    }

    HeapBlock* prev = block->m_prev;
    if (prev && prev->m_size > 0 && prev->m_offset + prev->m_size == block->m_offset) {
        block->m_size += prev->m_size;
        block->m_offset = prev->m_offset;
        block->m_prev = prev->m_prev;
        if (prev->m_prev) {
            prev->m_prev->m_next = block;
        } else {
            m_head = block;
        }
        m_pool.Release(prev);
    }
    HeapBlock* next = block->m_next;
    if (next && next->m_size > 0 && block->m_offset + block->m_size == next->m_offset) {
        block->m_size += next->m_size;
        block->m_next = next->m_next;
        if (next->m_next) {
            next->m_next->m_prev = block;
        } else {
            m_tail = block;
        }
        m_pool.Release(next);
    }
}

inline HeapMemory::HeapMemory(const HeapDesc& desc) : m_desc(&desc), m_buffer(nullptr) {
    if (m_desc->type == 1) {
        m_buffer = xgHeapAlloc(m_desc->size, 0x10000);
    }
}

inline HeapMemory::~HeapMemory() {
    switch (m_desc->type) {
    case 1:
        xgHeapFree(m_buffer);
        break;
    }
}

inline Heap::Heap() : m_arena(nullptr) {
    InitializeCriticalSectionAndSpinCount(reinterpret_cast<CRITICAL_SECTION*>(m_cs), 0);
    m_memory = nullptr;
}

Heap::~Heap() {
    Finalize();
    DeleteCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_cs));
}

ErrorCode Heap::Initialize(const HeapDesc& desc) {
    m_desc = desc;
    m_memory = XG_NEW HeapMemory(m_desc);
    if (!m_memory) {
        Finalize();
        return kErrorCode_Failed;
    }
    m_arena = XG_NEW HeapArena();
    if (!m_arena) {
        Finalize();
        return kErrorCode_Failed;
    }
    ErrorCode err = m_arena->Initialize(m_memory->GetBuffer(), desc.size, desc.max_blocks);
    if (err != kErrorCode_Success) {
        Finalize();
        return err;
    }
    return kErrorCode_Success;
}

void Heap::Finalize() {
    if (m_arena) {
        m_arena->Finalize();
        delete m_arena;
        m_arena = nullptr;
    }
    if (m_memory) {
        delete m_memory;
        m_memory = nullptr;
    }
}

inline void Heap::Lock() { EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_cs)); }

inline void Heap::Unlock() { LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(m_cs)); }

HeapBlock* Heap::Alloc(unsigned __int64 size, unsigned __int64 align, HeapSeek seek) {
    ScopedCS lock(m_cs);
    HeapBlock* block = m_arena->Alloc(size, align, seek);
    if (block) block->m_heap = this;
    return block;
}

inline void Heap::Free(HeapBlock* block) {
    ScopedCS lock(m_cs);
    m_arena->Release(block);
}

__forceinline void Heap::Query(HeapInfo& info) {
    ScopedCS lock(m_cs);
    info.size = m_desc.size;
    info.used_size = m_arena->GetUsedSize();
    info.max_blocks = m_desc.max_blocks;
    info.used_blocks = m_arena->GetUsedBlocks();
    info.buffer = m_memory->GetBuffer();
}

__forceinline int HeapArena::Walk(HeapEntry& entry) const {
    const HeapBlock* block = m_pool.GetAt(entry.index);
    int end;
    if (block) {
        entry.used = block->m_size < 0;
        entry.size = _abs64(block->m_size);
        entry.address = block->m_address;
        end = 0;
        ++entry.index;
        entry.name = nullptr;
        entry.line = 0;
    } else {
        end = 1;
        memset(&entry, 0, sizeof(entry));
    }
    return end;
}

__forceinline int Heap::Walk(HeapEntry& entry) const { return m_arena->Walk(entry); }

Heap* HeapCreate(const HeapDesc& desc) {
    Heap* heap = XG_NEW Heap();
    if (heap) {
        if (heap->Initialize(desc) != kErrorCode_Success) {
            delete heap;
        } else {
            return heap;
        }
    }
    return nullptr;
}

HeapBlock* HeapAlloc(Heap* heap, unsigned __int64 align, unsigned __int64 size, HeapSeek seek, const char*, int) {
    return heap ? heap->Alloc(size, align, seek) : nullptr;
}

void HeapFree(Heap* heap, HeapBlock* block) {
    if (!block) return;
    if (heap) heap->Free(block);
}

void HeapLock(Heap* heap) {
    if (heap) heap->Lock();
}

void HeapUnlock(Heap* heap) {
    if (heap) heap->Unlock();
}

void HeapQuery(Heap* heap, HeapInfo& info) {
    if (heap) {
        heap->Query(info);
    } else {
        memset(&info, 0, sizeof(info));
    }
}

int HeapWalk(Heap* heap, HeapEntry& entry) {
    if (heap) return heap->Walk(entry);
    memset(&entry, 0, sizeof(entry));
    return 1;
}

ErrorCode DefaultHeap::Initialize(const CreateParam& param) {
    if (param.local_size && param.local_max_blocks) {
        HeapDesc desc;
        desc.type = 0;
        desc.size = param.local_size;
        desc.max_blocks = param.local_max_blocks;
        s_local_handle = HeapCreate(desc);
        if (!s_local_handle) return static_cast<ErrorCode>(0xfffd0000);
    }

    if (param.main_size && param.main_max_blocks) {
        HeapDesc desc;
        desc.type = 1;
        desc.size = param.main_size;
        desc.max_blocks = param.main_max_blocks;
        s_main_handle = HeapCreate(desc);
        if (!s_main_handle) return kErrorCode_Failed;
    }

    return kErrorCode_Success;
}

void DefaultHeap::Finalize() {
    if (s_local_handle) {
        delete s_local_handle;
        s_local_handle = nullptr;
    }
    if (s_main_handle) {
        delete s_main_handle;
        s_main_handle = nullptr;
    }
}

Heap* DefaultHeap::LocalHandle() { return s_local_handle; }

Heap* DefaultHeap::MainHandle() { return s_main_handle; }

HeapBlock* VMalloc(unsigned __int64 align, unsigned __int64 size, HeapSeek seek, const char* name, int line) {
    return HeapAlloc(s_local_handle, align, size, seek, name, line);
}

HeapBlock* Malloc(unsigned __int64 align, unsigned __int64 size, HeapSeek seek, const char* name, int line) {
    return HeapAlloc(s_main_handle, align, size, seek, name, line);
}

void Free(HeapBlock* block) {
    if (block->m_heap) block->m_heap->Free(block);
}

}  // namespace GE
}  // namespace XG
