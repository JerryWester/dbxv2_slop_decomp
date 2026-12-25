#include <windows.h>
#include "XG/Heap.h"

namespace XG {

// State of the heap as far as the functions below use it. GUESS: all names.

// One of the ten pools for small blocks.
struct SmallPool {
    unsigned char unk00[0x40];
    CRITICAL_SECTION cs;        // 0x40
    unsigned char unk68[0x10];
};
static_assert(sizeof(SmallPool) == 0x78, "SmallPool size");

// End of a 64 KB page of a small pool.
struct SmallPage {
    unsigned char blocks[0xffe0];
    __int64 block_size;            // 0xffe0
};

// In front of a large block; the 8 bytes before the user pointer hold its
// distance from the start of the block.
struct LargeHeader {
    __int64 size;  // 0x00 negative for some blocks (GUESS: in use)
    unsigned char unk08[0x18];
};

extern int s_heap_initialized;             // dat_1805c2d50
extern unsigned char s_small_pages[0x10000];  // dat_1805c2d60, by bits 16 to 31 of the address
extern CRITICAL_SECTION s_large_cs;        // dat_1805d2ec0
extern SmallPool s_small_pools[10];        // dat_1805d2f00

void* HeapAlloc(unsigned __int64 size) {
    return g_heap.Alloc(size, 16, nullptr, 0, nullptr);
}

void* HeapAlloc(const char* name, int line, const char* file,
                unsigned __int64 size, unsigned __int64 align) {
    return g_heap.Alloc(size, align, name, line, file);
}

void HeapFree(void* pointer) { g_heap.Free(pointer); }

void* HeapRealloc(void* p, unsigned __int64 size) { return HeapRealloc(nullptr, 0, nullptr, p, size, 16); }

unsigned __int64 HeapSize(const void* p) {
    unsigned __int64 address = reinterpret_cast<unsigned __int64>(p);
    if (s_small_pages[static_cast<unsigned short>(address >> 16)])
        return reinterpret_cast<const SmallPage*>(address & ~0xffffull)->block_size;
    if (p) {
        const char* block = static_cast<const char*>(p) - static_cast<const __int64*>(p)[-1];
        __int64 size = reinterpret_cast<const LargeHeader*>(block)[-1].size;
        if (size < 0) size = -size;
        return size;
    }
    return 0;
}

void HeapLock() {
    if (!s_heap_initialized) return;
    for (int i = 0; i < 10; ++i) EnterCriticalSection(&s_small_pools[i].cs);
    EnterCriticalSection(&s_large_cs);
}

void HeapUnlock() {
    if (!s_heap_initialized) return;
    for (int i = 0; i < 10; ++i) LeaveCriticalSection(&s_small_pools[i].cs);
    LeaveCriticalSection(&s_large_cs);
}
}  // namespace XG

XGCORE_API void* operator new(unsigned __int64 size, unsigned __int64 align) noexcept {
    return XG::g_heap.Alloc(size, align, nullptr, 0, nullptr);
}
XGCORE_API void* operator new[](unsigned __int64 size, unsigned __int64 align) noexcept {
    return XG::g_heap.Alloc(size, align, nullptr, 0, nullptr);
}


XGCORE_API void* operator new(unsigned __int64 size, const char* name, int line, const char* file,
                   unsigned __int64 align) noexcept {
    return XG::g_heap.Alloc(size, align, name, line, file);
}
XGCORE_API void* operator new[](unsigned __int64 size, const char* name, int line, const char* file,
                     unsigned __int64 align) noexcept {
    return XG::g_heap.Alloc(size, align, name, line, file);
}
XGCORE_API void* operator new(unsigned __int64 size, unsigned __int64 align, const char* name,
                   int line, const char* file) noexcept {
    return XG::g_heap.Alloc(size, align, name, line, file);
}
XGCORE_API void* operator new[](unsigned __int64 size, unsigned __int64 align, const char* name,
                     int line, const char* file) noexcept {
    return XG::g_heap.Alloc(size, align, name, line, file);
}

// The exported debug delete variants fold to one body; metadata is unused.
XGCORE_API void operator delete(void* pointer, const char*, int, const char*) noexcept { xgHeapFree(pointer); }
XGCORE_API void operator delete[](void* pointer, const char*, int, const char*) noexcept { xgHeapFree(pointer); }
XGCORE_API void operator delete(void* pointer, int, const char*, int, const char*) noexcept { xgHeapFree(pointer); }
XGCORE_API void operator delete[](void* pointer, int, const char*, int, const char*) noexcept { xgHeapFree(pointer); }
XGCORE_API void operator delete(void* pointer, unsigned __int64, int, const char*, int, const char*) noexcept { xgHeapFree(pointer); }
XGCORE_API void operator delete[](void* pointer, unsigned __int64, int, const char*, int, const char*) noexcept { xgHeapFree(pointer); }
