#include "Game/Common/FileRequest.h"

#include <cstddef>
#include <cstring>

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(FileRequest) == 0x168, "FileRequest size");
static_assert(offsetof(FileRequest, data) == 0x118, "FileRequest data offset");
static_assert(offsetof(FileRequest, delegate) == 0x128, "FileRequest delegate offset");
static_assert(offsetof(FileRequest, active) == 0x144, "FileRequest state offset");

FileRequest::FileRequest() {
    std::memset(pathBuffer, 0, sizeof(pathBuffer));
    path = pathBuffer;
    unknown110 = 0;
    priority = 0;
    data = nullptr;
    size = 0;
    unknown124 = 0;
    delegate = nullptr;
    unknown130 = 0;
    unknown138 = 0;
    result = 0;
    active = 0;
    unknown148 = 0;
    unknown150 = 0;
    next = nullptr;
    previous = nullptr;
}

int FileRequest::IsLoading() const {
    if (active) {
        if (delegate)
            return delegate->IsLoading();
        if (data || result)
            return 0;
    }
    return 1;
}

int FileRequest::IsReady() const {
    if (active) {
        if (delegate)
            return delegate->IsReady();
        if (data && !result)
            return 1;
    }
    return 0;
}

int FileRequest::GetResult() const {
    if (active) {
        if (delegate)
            return delegate->GetResult();
        return result;
    }
    return 0;
}

const void* FileRequest::GetData() const {
    if (delegate)
        return delegate->GetData();
    return data;
}

const char* FileRequest::GetPathBuffer() const {
    if (delegate)
        return delegate->GetPathBuffer();
    return pathBuffer;
}

const char* FileRequest::GetPath() const {
    if (delegate)
        return delegate->GetPath();
    return path;
}

unsigned int FileRequest::GetSize() const {
    if (delegate)
        return delegate->GetSize();
    return size;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
