#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

// Partial handle-wrapper ABI. Release operations and cleanup are unrecovered.
class XGCORE_API EmSemaphore {
public:
    EmSemaphore(int initial_count, int maximum_count);
    ~EmSemaphore();  // Declaration only; this unit recovers construction and waits.
    void Wait();
    void Wait(unsigned int milliseconds);

private:
    void* m_handle;  // 0x00
};

}  // namespace Eva
}  // namespace XG
