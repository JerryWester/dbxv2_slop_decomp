#include "Game/Common/FileRequestList.h"
#include "Game/Common/FileRequest.h"

#include <cstddef>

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
