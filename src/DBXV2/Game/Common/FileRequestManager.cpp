// Request ownership and list definitions share a TU so callers retain
// body-based throwing knowledge. The original source filename is unknown.
#include "Game/Common/FileRequest.h"
#include <cstddef>
#include <cstring>
#include <intrin.h>
#include <vector>
#include "Game/Common/FileRequestList.h"
#include "Game/Common/FileRequestManager.h"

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
static_assert(offsetof(FileRequest, unknown150) == 0x150, "FileRequest release stamp offset");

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

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(FileRequestList) == 0x20, "FileRequestList size");
static_assert(offsetof(FileRequestList, head) == 0x18, "FileRequestList head offset");
static_assert(offsetof(FileRequest, priority) == 0x114, "FileRequest priority offset");
static_assert(offsetof(FileRequest, next) == 0x158, "FileRequest next offset");
static_assert(offsetof(FileRequest, previous) == 0x160, "FileRequest previous offset");

namespace {

__forceinline void prependRange(FileRequestList* destination, FileRequest* first,
                                FileRequest* last, unsigned int count) {
    if (destination->head) {
        destination->head->previous = last;
        last->next = destination->head;
    } else {
        destination->tail = last;
        last->next = nullptr;
    }
    destination->size += count;
    destination->head = first;
}

}  // namespace

void FileRequestList::InsertByPriority(FileRequest* request) {
    for (auto* current = head; current; current = current->next) {
        if (current->priority >= request->priority) {
            request->next = current;
            request->previous = current->previous;
            if (current->previous)
                current->previous->next = request;
            else
                head = request;
            current->previous = request;
            ++size;
            return;
        }
    }

    request->next = nullptr;
    request->previous = tail;
    if (tail) {
        tail->next = request;
        ++size;
        tail = request;
    } else {
        ++size;
        head = request;
        tail = request;
    }
}

void FileRequestList::MoveFrontTo(unsigned int count, FileRequestList* destination) {
    if (count == 0)
        return;

    auto* first = head;
    auto* last = first;
    for (std::size_t remaining = count - 1; remaining != 0; --remaining)
        last = last->next;

    head = last->next;
    last->next = nullptr;
    if (head)
        head->previous = nullptr;
    else
        tail = nullptr;
    size -= count;
    prependRange(destination, first, last, count);
}

void FileRequestList::MoveBackTo(unsigned int count, FileRequestList* destination) {
    if (count == 0)
        return;

    auto* last = tail;
    auto* first = last;
    for (std::size_t remaining = count - 1; remaining != 0; --remaining)
        first = first->previous;

    tail = first->previous;
    first->previous = nullptr;
    if (tail)
        tail->next = nullptr;
    else
        head = nullptr;
    size -= count;
    prependRange(destination, first, last, count);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Common {

// External request operation; only its observed receiver ABI is identified.
void sub_1402deaa0(FileRequest* request);

namespace {
inline void prependRequest(FileRequestList& list, FileRequest* request) {
    if (list.head) {
        request->next = list.head;
        list.head->previous = request;
    } else {
        request->next = nullptr;
        list.tail = request;
    }
    request->previous = nullptr;
    list.head = request;
    ++list.size;
}
}  // namespace

static_assert(sizeof(FileRequestManager) == 0x1a0, "FileRequestManager working extent");
static_assert(offsetof(FileRequestManager, requests) == 0x10, "Request array offset");
static_assert(offsetof(FileRequestManager, list20) == 0x20, "First request list offset");
static_assert(offsetof(FileRequestManager, list120) == 0x120, "Last request list offset");
static_assert(offsetof(FileRequestManager, monitor140) == 0x140, "First monitor offset");
static_assert(offsetof(FileRequestManager, pending) == 0x168, "Pending list offset");
static_assert(offsetof(FileRequestManager, monitor178) == 0x178, "Last monitor offset");

FileRequestManager::FileRequestManager() : monitor140(0), monitor178(0) {
    requests = nullptr;
    Cleanup();
}

void FileRequestManager::InitializeRequests(unsigned int count) {
    Cleanup();
    requests = XG_NEW FileRequest[count];
    for (unsigned int i = 0; i < count; ++i)
        prependRequest(list20, &requests[i]);
    unknown08 = count;
    unknown18 = count;
}

void FileRequestManager::ConsolidateRequests() {
    MonitorLock lock(monitor140);
    list40.MoveBackTo(list40.size, &list20);
    list60.MoveBackTo(list60.size, &list20);
    list80.MoveBackTo(list80.size, &list20);
    listA0.MoveBackTo(listA0.size, &list20);
    listC0.MoveBackTo(listC0.size, &list20);
    listE0.MoveBackTo(listE0.size, &list20);
    list100.MoveBackTo(list100.size, &list20);
    list120.MoveBackTo(list120.size, &list20);
    for (FileRequest* request = list20.tail; request; request = request->previous) {
        if (request->delegate || request->unknown124 > 0)
            sub_1402deaa0(request);
    }
}

void FileRequestManager::ReconcileRequests(FileRequest* target) {
    if (!target->unknown110)
        return;
    MonitorLock lock(monitor140);
    FileRequestList* lists[] = {&list60, &list80};
    FileRequestList** current = lists;
    for (std::size_t remaining = 2; remaining; --remaining, ++current) {
        FileRequestList* list = *current;
        for (FileRequest* request = list->tail; request;) {
            FileRequest* previous = request->previous;
            if (request->unknown110 && request->pathBuffer[0] &&
                std::strcmp(request->path, target->path) == 0 &&
                std::strcmp(request->pathBuffer, target->pathBuffer) == 0 &&
                request != target) {
                sub_1402de6d0(request, target);
                if (request->next)
                    request->next->previous = request->previous;
                else
                    list->tail = request->previous;
                if (request->previous)
                    request->previous->next = request->next;
                else
                    list->head = request->next;
                request->next = nullptr;
                request->previous = nullptr;
                --list->size;
                prependRequest(listC0, request);
            }
            request = previous;
        }
    }
}

void FileRequestManager::RecycleIdleRequests() {
    MonitorLock lock(monitor140);
    for (FileRequest* request = list100.tail; request;) {
        FileRequest* previous = request->previous;
        if (!request->delegate && !(request->unknown124 > 0)) {
            if (request->next)
                request->next->previous = request->previous;
            else
                list100.tail = request->previous;
            if (request->previous)
                request->previous->next = request->next;
            else
                list100.head = request->next;
            request->next = nullptr;
            request->previous = nullptr;
            --list100.size;
            prependRequest(list20, request);
        }
        request = previous;
    }
}

void FileRequestManager::Cleanup() {
    if (requests) {
        delete[] requests;
        requests = nullptr;
    }
    list20.size = 0;
    list20.tail = nullptr;
    list20.head = nullptr;
    list40.size = 0;
    list40.tail = nullptr;
    list40.head = nullptr;
    list60.size = 0;
    list60.tail = nullptr;
    list60.head = nullptr;
    list80.size = 0;
    list80.tail = nullptr;
    list80.head = nullptr;
    listA0.size = 0;
    listA0.tail = nullptr;
    listA0.head = nullptr;
    listC0.size = 0;
    listC0.tail = nullptr;
    listC0.head = nullptr;
    listE0.size = 0;
    listE0.tail = nullptr;
    listE0.head = nullptr;
    list100.size = 0;
    list100.tail = nullptr;
    list100.head = nullptr;
    list120.size = 0;
    list120.tail = nullptr;
    list120.head = nullptr;
    std::list<FileRequest*>().swap(pending);
    unknown08 = 0;
    unknown18 = 0;
}

// Receiver ABIs are shared with FileThreadContext. Names remain address-based
// because the original member/free-function declarations are not recovered.
// Path-buffer and request-processing helpers remain external game providers.
void sub_1402ab2e0(char* destination, unsigned int capacity, const char* source);
// Canonicalize separators and resolve dot components without keeping a root
// prefix. Leading parent components are discarded, matching the original.
void sub_1402de880(FileRequest* request) {
    char buffer[0x100];
    sub_1402ab2e0(buffer, sizeof(buffer), request->pathBuffer);
    std::vector<char*> components;
    char* context = nullptr;
    char* token = strtok_s(buffer, "/\\", &context);
    while (token) {
        if (std::strcmp(token, ".") == 0) {
        } else if (std::strcmp(token, "..") == 0) {
            if (components.size() >= 1)
                components.resize(components.size() - 1);
        } else {
            components.push_back(token);
        }
        token = strtok_s(nullptr, "/\\", &context);
    }
    request->pathBuffer[0] = '\0';
    for (std::size_t i = 0; i < components.size(); ++i) {
        strcat_s(request->pathBuffer, sizeof(request->pathBuffer), components[i]);
        if (i < components.size() - 1)
            strcat_s(request->pathBuffer, sizeof(request->pathBuffer), "\\");
    }
}

namespace {
inline void detachRequest(FileRequestList& list, FileRequest* request) {
    if (request->next)
        request->next->previous = request->previous;
    else
        list.tail = request->previous;
    if (request->previous)
        request->previous->next = request->next;
    else
        list.head = request->next;
    request->next = nullptr;
    request->previous = nullptr;
    --list.size;
}
}

// Return unused reservations from list40 to the free list.
void sub_1402dda20(FileRequestManager* manager, unsigned int count, FileRequest** input) {
    MonitorLock lock(manager->monitor140);
    if (count) {
        for (std::size_t remaining = count; remaining; --remaining, ++input) {
            detachRequest(manager->list40, *input);
            prependRequest(manager->list20, *input);
        }
    }
}

void sub_1402de370(FileRequest* request, const char* path, unsigned int flags,
                   unsigned int priority, void* argument, void* callback) {
    sub_1402ab2e0(request->pathBuffer, 0x100, path);
    sub_1402de880(request);
    char character = request->pathBuffer[0];
    request->path = request->pathBuffer;
    if (character) {
        const char* current = request->pathBuffer + 1;
        while ((character = *current) != 0) {
            if (character == '/' || character == '\\')
                request->path = current + 1;
            ++current;
        }
    }
    request->unknown110 = flags;
    request->priority = priority;
    request->unknown130 = reinterpret_cast<FileRequest::CompletionCallback>(argument);
    request->unknown138 = callback;
    request->unknown124 = 1;
}

// Reserve from the free list and return the new reservation range in reverse
// traversal order. unknown18 tracks the minimum remaining free count.
void sub_1402de590(FileRequestManager* manager, unsigned int count, FileRequest** output) {
    MonitorLock lock(manager->monitor140);
    manager->list20.MoveFrontTo(count, &manager->list40);
    FileRequest* current = manager->list40.head;
    for (unsigned int i = 0; i < count; ++i) {
        output[count - i - 1] = current;
        current = current->next;
    }
    if (manager->unknown18 > manager->list20.size)
        manager->unknown18 = manager->list20.size;
}

// Queue deferred releases at the back of the separately locked SDK list.
void sub_1402de770(FileRequestManager* manager, unsigned int count, FileRequest** input) {
    MonitorLock lock(manager->monitor178);
    for (unsigned int i = 0; i < count; ++i)
        manager->pending.push_back(input[i]);
}

void sub_1402de860(FileRequest* request, void* argument) {
    request->unknown150 = reinterpret_cast<unsigned long long>(argument);
    _InterlockedExchange(reinterpret_cast<volatile long*>(&request->unknown148), 1);
}

// Submit initialized reservations, routing flagged requests to list60 and
// ordinary requests through list80's priority insertion. The native zero-ref,
// nondelegating branch prepends to list20 without detaching from list40.
void sub_1402dee00(FileRequestManager* manager, unsigned int count, FileRequest** input) {
    MonitorLock lock(manager->monitor140);
    if (count) {
        std::size_t remaining = count;
        do {
            FileRequest* request = *input;
            if (!request->delegate && !(request->unknown124 > 0)) {
                prependRequest(manager->list20, request);
            } else {
                detachRequest(manager->list40, request);
                request = *input;
                if (request->unknown110)
                    prependRequest(manager->list60, request);
                else
                    manager->list80.InsertByPriority(request);
            }
            ++input;
        } while (--remaining);
    }
}

// Resolve flagged requests against existing queues, avoiding delegation cycles.
// The original operation name and member/free-function scope are unknown.
void sub_1402dd760(FileRequestManager* manager) {
    MonitorLock lock(manager->monitor140);
    FileRequestList* lists[] = {&manager->listA0, &manager->listC0,
                               &manager->listE0, &manager->list100,
                               &manager->list120};
    for (FileRequest* request = manager->list60.tail; request;) {
        FileRequest* previous = request->previous;
        if (request->unknown110) {
            for (unsigned int i = 0; i < 5; ++i) {
                for (FileRequest* candidate = lists[i]->tail; candidate;
                     candidate = candidate->previous) {
                    if ((candidate->delegate || candidate->unknown124 > 0) &&
                        candidate->unknown110 && candidate->pathBuffer[0] &&
                        std::strcmp(candidate->path, request->path) == 0 &&
                        std::strcmp(candidate->pathBuffer, request->pathBuffer) == 0 &&
                        candidate != request) {
                        FileRequest* delegate = candidate->delegate;
                        while (delegate) {
                            if (delegate == request)
                                break;
                            delegate = delegate->delegate;
                        }
                        if (!delegate) {
                            sub_1402de6d0(request, candidate);
                            detachRequest(manager->list60, request);
                            prependRequest(manager->listC0, request);
                            goto nextRequest;
                        }
                    }
                }
            }
        }
        detachRequest(manager->list60, request);
        manager->list80.InsertByPriority(request);
    nextRequest:
        request = previous;
    }
}

// Publish completed batches before moving them into their active queues.
void sub_1402ddc10(FileRequestManager* manager) {
    MonitorLock lock(manager->monitor140);
    for (FileRequest* request = manager->listC0.tail; request;
         request = request->previous)
        request->active = 1;
    manager->listC0.MoveFrontTo(manager->listC0.size, &manager->listE0);
    for (FileRequest* request = manager->list120.tail; request;
         request = request->previous)
        request->active = 1;
    manager->list120.MoveFrontTo(manager->list120.size, &manager->list100);
}

std::list<FileRequest*>* sub_1402de050(FileRequestManager* manager) {
    return &manager->pending;
}

unsigned long long sub_1402de080(const FileRequest* request) {
    // Historical release producers still transport these opaque bits as void*.
    // FileSystem's arithmetic establishes a 64-bit stamp, not pointer ownership.
    return request->unknown150;
}

// Take one free request directly into the active E0 queue. The free list
// must be nonempty; its former head already has a null previous link.
void sub_1402ddcd0(FileRequestManager* manager, FileRequest** output) {
    MonitorLock lock(manager->monitor140);
    FileRequest* request = manager->list20.head;
    manager->list20.head = request->next;
    request->next = nullptr;
    if (manager->list20.head)
        manager->list20.head->previous = nullptr;
    else
        manager->list20.tail = nullptr;
    --manager->list20.size;
    if (manager->listE0.head)
        manager->listE0.head->previous = request;
    else
        manager->listE0.tail = request;
    request->next = manager->listE0.head;
    manager->listE0.head = request;
    ++manager->listE0.size;
    *output = request;
    request->active = 1;
}

// Worker-side lock; the caller performs the corresponding unlock.
void sub_1402de570(FileRequestManager* manager) {
    manager->monitor178.Lock();
}

// Notify before publishing data, then clear delegation/error/callback state.
void sub_1402de660(FileRequest* request, const void* data, unsigned int size) {
    if (request->unknown130)
        request->unknown130(request, data, size, request->unknown138);
    request->data = data;
    request->delegate = nullptr;
    request->result = 0;
    request->unknown130 = nullptr;
    request->unknown138 = nullptr;
    request->size = size;
}

namespace {
// The place from the back, -1 when the request is in another list.
inline int findRequest(const FileRequestList& list, const FileRequest* request) {
    FileRequest* current = list.tail;
    int index = 0;
    while (current) {
        if (current == request)
            return index;
        current = current->previous;
        ++index;
    }
    return -1;
}
}  // namespace

// The last request of the list that waits for a reader. It stays there.
FileRequest* sub_1402de090(FileRequestManager* manager) {
    MonitorLock lock(manager->monitor140);
    return manager->list80.tail;
}

// Reading begins.
void sub_1402ddd90(FileRequestManager* manager, FileRequest* request) {
    MonitorLock lock(manager->monitor140);
    detachRequest(manager->list80, request);
    prependRequest(manager->listA0, request);
}

// Reading is over, with or without data.
void sub_1402ddb20(FileRequestManager* manager, FileRequest* request) {
    MonitorLock lock(manager->monitor140);
    detachRequest(manager->listA0, request);
    prependRequest(manager->listC0, request);
}

// Gives back one reference each. A request that others still use stays active; one that the game threads have
// not seen as complete goes through list120, as in sub_1402ddc10.
void sub_1402deb50(FileRequestManager* manager, unsigned int count, FileRequest** input) {
    FileRequestList* lists[] = {&manager->listE0, &manager->listC0, &manager->list60,
                                &manager->list80, &manager->listA0, &manager->list40};
    MonitorLock lock(manager->monitor140);
    if (count) {
        std::size_t remaining = count;
        do {
            FileRequest* request = *input;
            for (unsigned int i = 0; i < 6; ++i) {
                if (findRequest(*lists[i], request) < 0)
                    continue;
                detachRequest(*lists[i], request);
                if (request->delegate || request->unknown124 > 0)
                    sub_1402deaa0(request);
                const unsigned int references = request->unknown124;
                if ((request->delegate || references) && references) {
                    if (lists[i] == &manager->listC0)
                        prependRequest(manager->list120, request);
                    else
                        prependRequest(manager->list100, request);
                } else {
                    prependRequest(manager->list20, request);
                }
                break;
            }
            ++input;
        } while (--remaining);
    }
}

void sub_1402dede0(FileRequestManager* manager, FileRequest* request) {
    sub_1402deb50(manager, 1, &request);
}

// Ends what sub_1402de570 begins.
void sub_1402de580(FileRequestManager* manager) {
    manager->monitor178.Unlock();
}

int sub_1402de350(const FileRequest* request) {
    return request->unknown148 != 0;
}

unsigned int sub_1402de360(const FileRequest* request) {
    return request->unknown110;
}

// Ends a request without data.
void sub_1402de630(FileRequest* request) {
    request->result = 1;
    request->data = nullptr;
    request->size = 0;
    request->delegate = nullptr;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
