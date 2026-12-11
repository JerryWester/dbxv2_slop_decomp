#pragma once
#include "XG/Api.h"
#include "XG/DateTime.h"
#include "XG/ErrorCode.h"

namespace XG {

enum FileMode {
    kFileMode_Read = 0,
    kFileMode_Write = 1,
};

enum FileSeekMode {
    kFileSeekMode_Begin = 0,
    kFileSeekMode_Current = 1,
    kFileSeekMode_End = 2,
};

struct DirEntry {
    char name[260];             // 0x000
    int type;                   // 0x104 (0 = unknown/hidden, 1 = directory, 2 = file)
    long long size;             // 0x108
    DateTime creation_time;     // 0x110
    DateTime last_access_time;  // 0x120
    DateTime last_write_time;   // 0x130
};

XGCORE_API void* FileOpen(const char* path, FileMode mode);
XGCORE_API void* FileOpen(const wchar_t* path, FileMode mode);
XGCORE_API void FileClose(void* handle);
XGCORE_API ErrorCode FileRead(void* handle, void* buffer, long long size, long long* read_size);
XGCORE_API ErrorCode FileWrite(void* handle, const void* data, long long size, long long* written);
XGCORE_API long long FileSeek(void* handle, long long offset, FileSeekMode mode);
XGCORE_API long long FileGetSize(void* handle);

XGCORE_API void* DirOpen(const char* path, DirEntry& entry);
XGCORE_API void* DirOpen(const wchar_t* path, DirEntry& entry);
XGCORE_API void DirClose(void* handle);
XGCORE_API int DirRead(void* handle, DirEntry& entry);
XGCORE_API ErrorCode DirCreate(const char* path);
XGCORE_API ErrorCode DirCreate(const wchar_t* path);
XGCORE_API ErrorCode DirDelete(const char* path);
XGCORE_API ErrorCode DirDelete(const wchar_t* path);

XGCORE_API int FindPath(const char* path);
XGCORE_API int IsDirectory(const char* path);

}  // namespace XG
