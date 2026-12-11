#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {

enum FileMode {
    kFileMode_Read = 0,
    kFileMode_Write = 1,
};

XGCORE_API ErrorCode DirCreate(const char* path);
XGCORE_API ErrorCode DirCreate(const wchar_t* path);
XGCORE_API void* FileOpen(const char* path, FileMode mode);
XGCORE_API void* FileOpen(const wchar_t* path, FileMode mode);
XGCORE_API ErrorCode FileWrite(void* handle, const void* data, long long size, long long* written);
XGCORE_API void FileClose(void* handle);

}  // namespace XG
