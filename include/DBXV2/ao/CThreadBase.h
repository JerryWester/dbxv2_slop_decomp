#pragma once
#include "XG/Monitor.h"
#include "XG/Thread.h"

namespace XG {
namespace ao {

class CMutex {
public:
    CMutex();
    virtual ~CMutex();

    void Lock();
    void Unlock();

private:
    friend class CThreadBase;
    __forceinline void lockInline() { m_monitor.Lock(); }
    __forceinline void unlockInline() { m_monitor.Unlock(); }

    Monitor m_monitor;  // +0x08 (size 0x28)
};

class CThreadBase {
public:
    CThreadBase();
    virtual ~CThreadBase();

    virtual void Run(void* arg) = 0;

    int IsFinished();
    int IsStop();
    void RequestStop();
    void Start(int core_id, ThreadPriority priority, unsigned int stack_size);
    void Wait();

private:
    __forceinline void requestStopInline();
    __forceinline void waitInline();
    unsigned int threadProc(void* arg);

    struct Work {
        void* handle;     // +0x00 (+0x08)
        int running;      // +0x08 (+0x10)
        int stop_flag;    // +0x0c (+0x14)
        int finished;     // +0x10 (+0x18)
        CMutex mutex;     // +0x18 (+0x20)
    };

    Work m_work;  // +0x08
};

}  // namespace ao
}  // namespace XG
