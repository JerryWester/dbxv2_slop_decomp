#pragma once
#include "XG/Api.h"

namespace XG {
XGCORE_API void* HeapAlloc(unsigned __int64 size);
// GUESS: (name, line, file, size, align); render_pass's operator new passes (0, 0, 0, size, 16).
XGCORE_API void* HeapAlloc(const char* name, int line, const char* file, unsigned __int64 size,
                           unsigned __int64 align);
XGCORE_API void HeapFree(void* p);
}  // namespace XG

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

// Aligned forms (exported as ??2@YAPEAX_K0PEBDH1@Z); inlined everywhere inside xgcore.
struct XgAlignedTag {};
__forceinline void* operator new(unsigned __int64 size, XgAlignedTag, unsigned __int64 align) noexcept {
    return xgHeapAlloc(size, align);
}
__forceinline void* operator new[](unsigned __int64 size, XgAlignedTag, unsigned __int64 align) noexcept {
    return xgHeapAlloc(size, align);
}
__forceinline void operator delete(void* p, XgAlignedTag, unsigned __int64) noexcept { xgHeapFree(p); }
__forceinline void operator delete[](void* p, XgAlignedTag, unsigned __int64) noexcept { xgHeapFree(p); }
#define XG_NEW_ALIGNED(align) new (XgAlignedTag(), align)

#pragma warning(disable : 4595)
inline void operator delete(void* p) { xgHeapFree(p); }
inline void operator delete[](void* p) { xgHeapFree(p); }
#else
// render_pass replaces the global operator new: std::_Allocate (sub_180017ff0)
// calls XG::HeapAlloc(nullptr, 0, nullptr, size, 16) directly.
#pragma warning(disable : 4595)
inline void* operator new(unsigned __int64 size) { return XG::HeapAlloc(nullptr, 0, nullptr, size, 16); }
// render_pass routes plain delete[] straight to XG::HeapFree (inlined at the
// call sites, with the noexcept terminate region MSVC adds around it).
inline void operator delete(void* p) { XG::HeapFree(p); }
inline void operator delete[](void* p) { XG::HeapFree(p); }
// The STL frees through the sized form (std::_Deallocate); it also lands in
// XG::HeapFree (vector destructors call __imp_?HeapFree directly).
inline void operator delete(void* p, unsigned __int64) { XG::HeapFree(p); }
#endif

#define XG_SAFE_DELETE_ARRAY(p) do { if (p) { delete[] (p); (p) = nullptr; } } while (0)
