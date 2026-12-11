#include "Game/Common/FileRequestManager.h"
#include "Game/Common/FileRequest.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Common {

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
