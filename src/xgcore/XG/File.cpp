#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include "XG/File.h"

#include <cstring>
#include <string>

namespace XG {

void SetDirEntry(DirEntry& entry, const WIN32_FIND_DATAW& fd) {
    WideCharToMultiByte(CP_ACP, 0, fd.cFileName, -1, entry.name, MAX_PATH, nullptr, nullptr);

    if (!(fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_TEMPORARY))) {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            entry.type = 1;
        } else if (fd.dwFileAttributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NORMAL)) {
            entry.type = 2;
        } else {
            entry.type = 0;
        }
    } else {
        entry.type = 0;
    }

    entry.size = static_cast<DWORD>(fd.nFileSizeHigh * MAXDWORD + fd.nFileSizeLow);

    FILETIME local_ft;
    FileTimeToLocalFileTime(&fd.ftCreationTime, &local_ft);
    ConvertDateTime(local_ft, entry.creation_time);
    FileTimeToLocalFileTime(&fd.ftLastAccessTime, &local_ft);
    ConvertDateTime(local_ft, entry.last_access_time);
    FileTimeToLocalFileTime(&fd.ftLastWriteTime, &local_ft);
    ConvertDateTime(local_ft, entry.last_write_time);
}

void* FileOpen(const wchar_t* path, FileMode mode) {
    if (mode == kFileMode_Read) {
        return CreateFileW(
            path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    }
    if (mode == kFileMode_Write) {
        return CreateFileW(
            path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    }
    return INVALID_HANDLE_VALUE;
}

ErrorCode FileRead(void* handle, void* buffer, long long size, long long* read_size) {
    if (size >= 0xFFFFFFFFLL) {
        return kErrorCode_InvalidArg;
    }
    DWORD bytes_read = 0;
    if (!ReadFile(handle, buffer, static_cast<DWORD>(size), &bytes_read, nullptr)) {
        bytes_read = 0;
    }
    if (read_size) {
        *read_size = bytes_read;
    }
    return kErrorCode_Success;
}

ErrorCode FileWrite(void* handle, const void* data, long long size, long long* written) {
    if (size >= 0xFFFFFFFFLL) {
        return kErrorCode_InvalidArg;
    }
    DWORD bytes_written = 0;
    if (!WriteFile(handle, data, static_cast<DWORD>(size), &bytes_written, nullptr)) {
        bytes_written = 0;
    }
    if (written) {
        *written = bytes_written;
    }
    return kErrorCode_Success;
}

long long FileSeek(void* handle, long long offset, FileSeekMode mode) {
    LARGE_INTEGER li;
    li.QuadPart = offset;
    if (!SetFilePointerEx(handle, li, &li, static_cast<DWORD>(mode))) {
        li.QuadPart = -1;
    }
    return li.QuadPart;
}

long long FileGetSize(void* handle) {
    LARGE_INTEGER li;
    GetFileSizeEx(handle, &li);
    return li.QuadPart;
}

void* DirOpen(const wchar_t* path, DirEntry& entry) {
    std::wstring pattern(path);
    pattern += L"\\*";

    WIN32_FIND_DATAW fd;
    std::memset(&fd, 0, sizeof(fd));
    HANDLE ret = INVALID_HANDLE_VALUE;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        SetDirEntry(entry, fd);
        ret = h;
    }
    return ret;
}

void DirClose(void* handle) {
    FindClose(handle);
}

int DirRead(void* handle, DirEntry& entry) {
    WIN32_FIND_DATAW fd;
    std::memset(&fd, 0, sizeof(fd));
    if (FindNextFileW(handle, &fd)) {
        SetDirEntry(entry, fd);
        return 1;
    }
    return 0;
}

ErrorCode DirCreate(const wchar_t* path) {
    if (!path) {
        return kErrorCode_InvalidArg;
    }
    std::wstring s(path);
    size_t pos = s.rfind(L'\\');
    ErrorCode ret = kErrorCode_Success;
    if (pos != std::wstring::npos) {
        s.erase(pos);
        if (DirCreate(s.c_str()) == kErrorCode_Success) {
            if (!CreateDirectoryW(s.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
                ret = kErrorCode_InvalidArg;
            }
        }
    }
    return ret;
}

ErrorCode DirDelete(const wchar_t* path) {
    if (!RemoveDirectoryW(path)) {
        return kErrorCode_InvalidArg;
    }
    return kErrorCode_Success;
}

std::wstring AnsiToWide(const char* src) {
    int len = MultiByteToWideChar(CP_ACP, 0, src, -1, nullptr, 0);
    std::wstring dst(len, L'\0');
    MultiByteToWideChar(CP_ACP, 0, src, -1, &dst[0], len);
    return dst;
}

void* FileOpen(const char* path, FileMode mode) {
    return FileOpen(AnsiToWide(path).c_str(), mode);
}

void* DirOpen(const char* path, DirEntry& entry) {
    return DirOpen(AnsiToWide(path).c_str(), entry);
}

ErrorCode DirCreate(const char* path) {
    return DirCreate(AnsiToWide(path).c_str());
}

ErrorCode DirDelete(const char* path) {
    return DirDelete(AnsiToWide(path).c_str());
}

int FindPath(const char* path) {
    if (!path) {
        return 0;
    }
    WIN32_FIND_DATAA fd;
    int ret = 1;
    HANDLE h = FindFirstFileA(path, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD attr = GetFileAttributesA(path);
        if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
            ret = 0;
        }
    }
    FindClose(h);
    return ret;
}

int IsDirectory(const char* path) {
    if (!path) {
        return 0;
    }
    char buf[MAX_PATH];
    std::strncpy(buf, path, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    if (buf[0] == '\0') {
        return 1;
    }
    if (!std::strchr(buf, '\\')) {
        return 0;
    }
    size_t len = std::strlen(buf);
    if (len != 0 && *(buf + len - 1) == '\\') {
        *(buf + len - 1) = '\0';
    }
    return FindPath(buf);
}

}  // namespace XG
