#pragma once
#include "XG/Api.h"

namespace XG {
XGCORE_API void* HeapAlloc(unsigned __int64 size);
XGCORE_API void HeapFree(void* p);
}  // namespace XG

// xgcore exports these allocation forms (see config/xgcore/symbols.txt).
// GUESS: parameter meaning (name, line, file). render_pass passes
// (nullptr, -1, nullptr), so the game probably wraps them in a macro.
XGCORE_API void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
XGCORE_API void* operator new[](unsigned __int64 size, const char* name, int line, const char* file);
XGCORE_API void operator delete(void* p, const char* name, int line, const char* file);
XGCORE_API void operator delete[](void* p, const char* name, int line, const char* file);

#define XG_NEW new (nullptr, -1, nullptr)

// render_pass routes plain delete[] straight to XG::HeapFree (inlined at the
// call sites, with the noexcept terminate region MSVC adds around it).
inline void operator delete(void* p) { XG::HeapFree(p); }
inline void operator delete[](void* p) { XG::HeapFree(p); }

#define XG_SAFE_DELETE_ARRAY(p) do { if (p) { delete[] (p); (p) = nullptr; } } while (0)
