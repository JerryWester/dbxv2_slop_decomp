#pragma once
#include "XG/Api.h"

namespace XG {

// Partial handle-wrapper ABI; complete object size and copy policy are unreviewed.
class XGCORE_API Semaphore {
    // The DLL exports no copy members.
    Semaphore(const Semaphore&) = delete;
    Semaphore& operator=(const Semaphore&) = delete;

public:
    // Export folds with EmSemaphore's constructor; definition is outside this TU.
    Semaphore(int initial_count, int maximum_count);
    ~Semaphore();

    void Release(int count);
    void Wait(int count);

private:
    void* m_handle;  // 0x00
};

}  // namespace XG
