#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

class FileRequest;

// An intrusive list: destruction restores its table but does not own requests.
// The manager constructs and clears nine separate instances of this class.
class FileRequestList {
public:
    FileRequestList() : size(0), tail(nullptr), head(nullptr) {}
    virtual ~FileRequestList() {}

    void InsertByPriority(FileRequest* request);

    // The destination must be a separate list and count must not exceed size.
    void MoveFrontTo(unsigned int count, FileRequestList* destination);
    void MoveBackTo(unsigned int count, FileRequestList* destination);

    unsigned int size;
    FileRequest* tail;
    FileRequest* head;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
