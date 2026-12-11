#pragma once
#include "XG/Api.h"

namespace XG {

// Backslash-delimited path string helpers (XG/Path.cpp). Every helper
// ignores null strings.

// Splits path into optional drive (through ':'), directory (through the
// last '\\'), file name and extension (after the last '.'). Each output may
// be null. The file name is written only when an extension separator is found.
XGCORE_API void SplitPath(const char* path, char* drive, char* dir, char* fname, char* ext);  // 0x1800d4b20
// Appends a '\\' to a nonempty path that does not already end in one, then
// appends tail without its own leading '\\'.
XGCORE_API void AppendPath(char* path, const char* tail);            // 0x1800d4ca0
XGCORE_API void AppendPathW(wchar_t* path, const wchar_t* tail);     // 0x1800d4d10
// Rewrites every '/' as '\\'.
XGCORE_API void CanonicalizeDelimiter(char* path);                   // 0x1800d4d80
XGCORE_API void AddDelimiter(char* path);                            // 0x1800d4dc0
XGCORE_API void AddDelimiterW(wchar_t* path);                        // 0x1800d4df0
// Drops one trailing '\\'.
XGCORE_API void RemoveDelimiter(char* path);                         // 0x1800d4e20

}  // namespace XG
