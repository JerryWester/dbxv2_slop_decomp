#pragma once
#include "XG/Monitor.h"

namespace XG {

// The lock every call into the movie library runs under. Lock and Unlock fold
// with ao::CMutex, whose layout is the same.
class COggyMutex {
    friend class COggyMutexLocker;

public:
    COggyMutex();           // 0x1407944b0
    virtual ~COggyMutex();  // 0x140794520

    void Lock();    // 0x140047f50
    void Unlock();  // 0x140048090

private:
    Monitor m_monitor;  // +0x08
};
static_assert(sizeof(COggyMutex) == 0x30, "COggyMutex size");

class COggyMutexLocker {
public:
    explicit COggyMutexLocker(COggyMutex* mutex);  // 0x1407944e0
    virtual ~COggyMutexLocker();                   // 0x140794540

private:
    COggyMutex* m_mutex;
};

}  // namespace XG
