#pragma once

namespace XG {
namespace Game {
namespace Common {

struct FileRequest;

struct FileRequestList {
    void InsertByPriority(FileRequest* request);

    // The destination must be a separate list and count must not exceed size.
    void MoveFrontTo(unsigned int count, FileRequestList* destination);
    void MoveBackTo(unsigned int count, FileRequestList* destination);

    const void* methods;
    unsigned int size;
    FileRequest* tail;
    FileRequest* head;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
