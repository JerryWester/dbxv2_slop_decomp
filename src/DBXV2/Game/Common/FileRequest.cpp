#include "Game/Common/FileRequest.h"

#include <cstddef>
#include <cstring>

namespace XG {
namespace Game {
namespace Common {

void sub_1402de6d0(FileRequest* request, FileRequest* target) {
    while (target->delegate)
        target = target->delegate;
    std::memset(request->pathBuffer, 0, sizeof(request->pathBuffer));
    request->path = request->pathBuffer;
    request->data = nullptr;
    request->size = 0;
    target->unknown124 += request->unknown124;
    request->unknown124 = 0;
    request->delegate = target;
    request->unknown130 = 0;
    request->unknown138 = 0;
    request->result = 0;
}

void sub_1402deaa0(FileRequest* request) {
    if (request->delegate) {
        sub_1402deaa0(request->delegate);
    } else if (request->unknown124 > 1) {
        --request->unknown124;
        return;
    }
    request->pathBuffer[0] = '\0';
    request->path = request->pathBuffer;
    request->unknown110 = 0;
    request->priority = 0;
    if (request->data) {
        ReleaseRequestData(request->data);
        request->data = nullptr;
    }
    request->size = 0;
    request->unknown124 = 0;
    request->delegate = nullptr;
    request->unknown130 = 0;
    request->unknown138 = 0;
    request->result = 0;
    request->active = 0;
    request->unknown148 = 0;
    request->unknown150 = 0;
}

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
