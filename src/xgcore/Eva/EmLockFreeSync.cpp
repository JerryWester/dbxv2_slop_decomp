#include "Eva/EmLockFreeSync.h"
#include <windows.h>
#include <intrin.h>

namespace XG {
namespace Eva {

EmLockFreeSync::EmLockFreeSync(int yield)
    : m_count(0), m_thread_id(0), m_yield(yield) {}

void EmLockFreeSync::Lock() {
    long previous;
    while ((previous = _InterlockedCompareExchange(reinterpret_cast<volatile long*>(&m_count), 1, 0)) != 0) {
        if (GetCurrentThreadId() == m_thread_id) {
            _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_count));
            break;
        }
        if (m_yield) Sleep(0);
    }
    m_thread_id = GetCurrentThreadId();
}

void EmLockFreeSync::Unlock() {
    if (m_count > 1) {
        _InterlockedDecrement(reinterpret_cast<volatile long*>(&m_count));
    } else {
        m_thread_id = 0;
        _InterlockedExchange(reinterpret_cast<volatile long*>(&m_count), 0);
    }
}

}  // namespace Eva
}  // namespace XG
