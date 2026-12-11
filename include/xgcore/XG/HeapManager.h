#pragma once
// The heap manager on its own, for xgcore TUs that allocate from it directly
// without the inline global plain operator new/delete that XG/Heap.h installs
// (those change how this TU inlines STL deallocation).
#include "XG/Api.h"

// xgcore exports these allocation forms (see config/xgcore/symbols.txt).
// GUESS: parameter meaning (name, line, file). render_pass passes
// (nullptr, -1, nullptr), so the game probably wraps them in a macro.
XGCORE_API void* operator new(unsigned __int64 size, const char* name, int line, const char* file) noexcept;
XGCORE_API void* operator new[](unsigned __int64 size, const char* name, int line, const char* file) noexcept;
XGCORE_API void operator delete(void* p, const char* name, int line, const char* file) noexcept;
XGCORE_API void operator delete[](void* p, const char* name, int line, const char* file) noexcept;

#define XG_NEW new (nullptr, -1, nullptr)

#ifdef XGCORE_EXPORTS
namespace XG {
// The heap behind every allocation form (sub_1800d17f0 Alloc, sub_1800d1890 Free).
// GUESS: a global instance; LTCG dropped the unused `this`, so the target's call
// sites leave rcx unset where ours load the instance.
class HeapManager {
public:
    void* Alloc(unsigned __int64 size, unsigned __int64 align, const char* name, int line, const char* file);
    void Free(void* p);
};
extern HeapManager g_heap;
}  // namespace XG

__forceinline void* xgHeapAlloc(unsigned __int64 size, unsigned __int64 align) {
    return XG::g_heap.Alloc(size, align, nullptr, -1, nullptr);
}
__forceinline void xgHeapFree(void* p) { XG::g_heap.Free(p); }

// Visible inside xgcore where the original inlined debug allocation wrappers.
inline void* operator new(unsigned __int64 size, const char* name, int line, const char* file) noexcept {
    return XG::g_heap.Alloc(size, 16, name, line, file);
}
inline void* operator new[](unsigned __int64 size, const char* name, int line, const char* file) noexcept {
    return XG::g_heap.Alloc(size, 16, name, line, file);
}
#endif
