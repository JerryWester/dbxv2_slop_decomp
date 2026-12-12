#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmMaterialContainer;
struct EMM_HEADER;
struct EMM_MATERIAL_INFO;

// Builds a container from a loaded EMM file; null on failure. The size is not used.
XGCORE_API EmMaterialContainer* emCreateMaterialContainer(const EMM_HEADER* header, unsigned int size);
XGCORE_API void emReleaseMaterialContainer(EmMaterialContainer* container);

// Win32 file writing for the Em* Save functions. swap_endian writes big-endian values.
XGCORE_API void* emCreateFile(const char* path);
XGCORE_API void emCloseHandle(void* file);
XGCORE_API void emWriteFile8(void* file, const void* data, int size);
XGCORE_API void emWriteFile16(void* file, unsigned short value, int swap_endian);
XGCORE_API void emWriteFile32(void* file, float value, int swap_endian);
XGCORE_API void emWriteFile32(void* file, unsigned int value, int swap_endian);
// Move the file pointer; position (may be null) gets the new one. Return 1 on success.
XGCORE_API int emSetFilePointerBegin(void* file, __int64 offset, __int64* position);
XGCORE_API int emSetFilePointerCurrent(void* file, __int64 offset, __int64* position);
XGCORE_API int emSetFilePointerEnd(void* file, __int64 offset, __int64* position);

// Index of the named parameter in an EMM material, or -1.
XGCORE_API int emFindParameterIndex(const char* name, const EMM_MATERIAL_INFO* info);

}  // namespace Eva
}  // namespace XG
