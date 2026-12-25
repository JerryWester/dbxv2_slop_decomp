#pragma once
#include <windows.h>

namespace XG {
namespace Eva {

class EmCriticalSection {
public:
    EmCriticalSection();
    explicit EmCriticalSection(unsigned int spin_count) {
        InitializeCriticalSectionAndSpinCount(&m_cs, spin_count);
    }
    ~EmCriticalSection() { DeleteCriticalSection(&m_cs); }
    void Enter() { EnterCriticalSection(&m_cs); }
    void Leave() { LeaveCriticalSection(&m_cs); }

private:
    friend class EmScopedLock;
    CRITICAL_SECTION m_cs;
};

// Holds a critical section for a scope.
class EmScopedLock {
public:
    explicit EmScopedLock(CRITICAL_SECTION& cs) : m_cs(&cs) { EnterCriticalSection(m_cs); }
    explicit EmScopedLock(EmCriticalSection& cs) : EmScopedLock(cs.m_cs) {}
    ~EmScopedLock() { LeaveCriticalSection(m_cs); }

private:
    CRITICAL_SECTION* m_cs;
};

}  // namespace Eva
}  // namespace XG
