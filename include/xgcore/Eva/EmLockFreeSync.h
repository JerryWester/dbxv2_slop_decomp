#pragma once
#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

// Recursive thread-ID lock using the original Windows interlocked operations.
class XGCORE_API EmLockFreeSync : public NonCopyable<EmLockFreeSync> {
    EmLockFreeSync& operator=(const EmLockFreeSync&) = delete;  // not exported

public:
    explicit EmLockFreeSync(int yield = 0);
    void Lock();
    void Unlock();

private:
    unsigned long m_count;      // 0x00
    unsigned long m_thread_id;  // 0x04
    int m_yield;                // 0x08  Sleep(0) on contention when nonzero.
};

}  // namespace Eva
}  // namespace XG
