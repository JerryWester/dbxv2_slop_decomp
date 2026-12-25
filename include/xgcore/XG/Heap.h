#pragma once
#include "XG/Api.h"

namespace XG {
XGCORE_API void* HeapAlloc(unsigned __int64 size);
// GUESS: (name, line, file, size, align); render_pass's operator new passes (0, 0, 0, size, 16).
XGCORE_API void* HeapAlloc(const char* name, int line, const char* file, unsigned __int64 size,
                           unsigned __int64 align);
XGCORE_API void HeapFree(void* p);
XGCORE_API void* HeapRealloc(void* p, unsigned __int64 size);
// GUESS: the first three arguments as in HeapAlloc.
XGCORE_API void* HeapRealloc(const char* name, int line, const char* file, void* p, unsigned __int64 size,
                             unsigned __int64 align);
// Usable size of a block, 0 for a null pointer.
XGCORE_API unsigned __int64 HeapSize(const void* p);
// Hold and release every pool of the heap at once.
XGCORE_API void HeapLock();
XGCORE_API void HeapUnlock();
}  // namespace XG

#include "XG/HeapManager.h"

#ifdef XGCORE_EXPORTS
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
// In most DBXV2 functions that expand this form, the HeapAlloc call sits in a
// terminate region, so the original was noexcept there (138 of 204 call sites;
// #1626). A TU with that evidence defines the macro before its first include.
#ifndef XG_HEAP_NEW_NOEXCEPT
#define XG_HEAP_NEW_NOEXCEPT
#endif
inline void* operator new(unsigned __int64 size) XG_HEAP_NEW_NOEXCEPT { return XG::HeapAlloc(nullptr, 0, nullptr, size, 16); }
// render_pass routes plain delete[] straight to XG::HeapFree (inlined at the
// call sites, with the noexcept terminate region MSVC adds around it).
inline void operator delete(void* p) { XG::HeapFree(p); }
inline void operator delete[](void* p) { XG::HeapFree(p); }
// The STL frees through the sized form (std::_Deallocate); it also lands in
// XG::HeapFree (vector destructors call __imp_?HeapFree directly).
inline void operator delete(void* p, unsigned __int64) { XG::HeapFree(p); }
#endif

#define XG_SAFE_DELETE_ARRAY(p) do { if (p) { delete[] (p); (p) = nullptr; } } while (0)
