#include "Game/Common/FileRequest.h"

#include <cstddef>

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(FileRequest) == 0x168, "FileRequest size");
static_assert(offsetof(FileRequest, data) == 0x118, "FileRequest data offset");
static_assert(offsetof(FileRequest, delegate) == 0x128, "FileRequest delegate offset");
static_assert(offsetof(FileRequest, active) == 0x144, "FileRequest state offset");

namespace {

struct FileHandleMethods {
    int (*isLoading)(const IFileHandle*);
    int (*isReady)(const IFileHandle*);
    int (*getResult)(const IFileHandle*);
    const void* reserved;
    const void* (*getData)(const IFileHandle*);
    const char* (*getPathBuffer)(const IFileHandle*);
    const char* (*getPath)(const IFileHandle*);
    unsigned int (*getSize)(const IFileHandle*);
};

__forceinline const FileHandleMethods* fileHandleMethods(const IFileHandle* handle) {
    return *reinterpret_cast<const FileHandleMethods* const*>(handle);
}

}  // namespace

int FileRequest::IsLoading() const {
    if (active) {
        if (delegate)
            return fileHandleMethods(delegate)->isLoading(delegate);
        if (data || result)
            return 0;
    }
    return 1;
}

int FileRequest::IsReady() const {
    if (active) {
        if (delegate)
            return fileHandleMethods(delegate)->isReady(delegate);
        if (data && !result)
            return 1;
    }
    return 0;
}

int FileRequest::GetResult() const {
    if (active) {
        if (delegate)
            return fileHandleMethods(delegate)->getResult(delegate);
        return result;
    }
    return 0;
}

const void* FileRequest::GetData() const {
    if (delegate)
        return fileHandleMethods(delegate)->getData(delegate);
    return data;
}

const char* FileRequest::GetPathBuffer() const {
    if (delegate)
        return fileHandleMethods(delegate)->getPathBuffer(delegate);
    return pathBuffer;
}

const char* FileRequest::GetPath() const {
    if (delegate)
        return fileHandleMethods(delegate)->getPath(delegate);
    return path;
}

unsigned int FileRequest::GetSize() const {
    if (delegate)
        return fileHandleMethods(delegate)->getSize(delegate);
    return size;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
