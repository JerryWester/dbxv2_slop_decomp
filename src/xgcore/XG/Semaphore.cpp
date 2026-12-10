#include "XG/Semaphore.h"
#include <windows.h>

namespace XG {

Semaphore::~Semaphore() { CloseHandle(m_handle); }

void Semaphore::Release(int count) { ReleaseSemaphore(m_handle, count, nullptr); }

void Semaphore::Wait(int count) {
    for (; count > 0; --count) {
        WaitForSingleObject(m_handle, INFINITE);
    }
}

}  // namespace XG
