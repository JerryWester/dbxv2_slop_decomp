#include "XG/Heap.h"

namespace XG {
void* HeapAlloc(unsigned __int64 size) {
    return g_heap.Alloc(size, 16, nullptr, 0, nullptr);
}

void* HeapAlloc(const char* name, int line, const char* file,
                unsigned __int64 size, unsigned __int64 align) {
    return g_heap.Alloc(size, align, name, line, file);
}

void HeapFree(void* pointer) { g_heap.Free(pointer); }
}  // namespace XG

XGCORE_API void* operator new(unsigned __int64 size, unsigned __int64 align) noexcept {
    return XG::g_heap.Alloc(size, align, nullptr, 0, nullptr);
}
XGCORE_API void* operator new[](unsigned __int64 size, unsigned __int64 align) noexcept {
    return XG::g_heap.Alloc(size, align, nullptr, 0, nullptr);
}
XGCORE_API void* operator new(unsigned __int64 size, const char* name, int line, const char* file) noexcept {
    return XG::g_heap.Alloc(size, 16, name, line, file);
}
XGCORE_API void* operator new[](unsigned __int64 size, const char* name, int line, const char* file) noexcept {
    return XG::g_heap.Alloc(size, 16, name, line, file);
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
