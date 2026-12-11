#include "Game/Common/FileRequestManager.h"
#include "Game/Common/FileRequest.h"
#include <cstddef>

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
    std::list<void*>().swap(pending);
    unknown08 = 0;
    unknown18 = 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
