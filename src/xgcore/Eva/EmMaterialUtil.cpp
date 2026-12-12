#include "Eva/EmMaterialUtil.h"
#include "Eva/EmMaterialContainer.h"
#include "XG/Heap.h"
#include <windows.h>
#include <string.h>

namespace XG {
namespace Eva {

namespace {

inline unsigned short SwapEndian(unsigned short value) {
    return static_cast<unsigned short>((value >> 8) | (value << 8));
}

inline unsigned int SwapEndian(unsigned int value) {
    return ((value & 0x00ff0000) | (value >> 16)) >> 8 | ((value & 0x0000ff00) | (value << 16)) << 8;
}

inline int SetFilePointer(void* file, __int64 offset, __int64* position, DWORD method) {
    LARGE_INTEGER distance;
    LARGE_INTEGER result;
    distance.QuadPart = offset;
    int ok = SetFilePointerEx(file, distance, &result, method) != 0;
    if (position) *position = result.QuadPart;
    return ok;
}

}  // namespace

EmMaterialContainer* emCreateMaterialContainer(const EMM_HEADER* header, unsigned int) {
    EmMaterialContainer* container = XG_NEW EmMaterialContainer(nullptr);
    if (container->Create(header) == 0) return container;
    container->m_impl->ReleaseResource();
    EmMaterialContainer::Impl::Release(container);
    return nullptr;
}

void emReleaseMaterialContainer(EmMaterialContainer* container) {
    if (container) {
        container->m_impl->ReleaseResource();
        EmMaterialContainer::Impl::Release(container);
    }
}

void* emCreateFile(const char* path) {
    HANDLE file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        GetLastError();
        return nullptr;
    }
    return file;
}

void emCloseHandle(void* file) { CloseHandle(file); }

void emWriteFile8(void* file, const void* data, int size) {
    DWORD written;
    WriteFile(file, data, size, &written, nullptr);
}

void emWriteFile16(void* file, unsigned short value, int swap_endian) {
    DWORD written;
    if (swap_endian) value = SwapEndian(value);
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

void emWriteFile32(void* file, float value, int swap_endian) {
    DWORD written;
    float data = value;
    if (swap_endian) {
        unsigned int bits = SwapEndian(*reinterpret_cast<unsigned int*>(&data));
        data = *reinterpret_cast<float*>(&bits);
    }
    WriteFile(file, &data, sizeof(data), &written, nullptr);
}

void emWriteFile32(void* file, unsigned int value, int swap_endian) {
    DWORD written;
    if (swap_endian) value = SwapEndian(value);
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

int emSetFilePointerBegin(void* file, __int64 offset, __int64* position) {
    return SetFilePointer(file, offset, position, FILE_BEGIN);
}

int emSetFilePointerCurrent(void* file, __int64 offset, __int64* position) {
    return SetFilePointer(file, offset, position, FILE_CURRENT);
}

int emSetFilePointerEnd(void* file, __int64 offset, __int64* position) {
    return SetFilePointer(file, offset, position, FILE_END);
}

int emFindParameterIndex(const char* name, const EMM_MATERIAL_INFO* info) {
    if (!info || !name) return -1;
    for (int i = 0; i < info->param_count; ++i) {
        if (_stricmp(name, reinterpret_cast<const char*>(&info->params[i])) == 0) return i;
    }
    return -1;
}

}  // namespace Eva
}  // namespace XG
