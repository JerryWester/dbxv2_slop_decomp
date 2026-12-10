#include "ao/CThreadBase.h"
#include "XG/Heap.h"

namespace XG {
namespace ao {

CMutex::CMutex() : m_monitor(0) {}

inline CMutex::~CMutex() {}

void CMutex::Lock() {
    lockInline();
}

void CMutex::Unlock() {
    unlockInline();
}

CThreadBase::CThreadBase() {
    m_work.running = 0;
    m_work.stop_flag = 0;
    m_work.finished = 0;
}

__forceinline void CThreadBase::requestStopInline() {
    if (m_work.running) {
        m_work.mutex.lockInline();
        m_work.stop_flag = 1;
        m_work.mutex.unlockInline();
    }
}

__forceinline void CThreadBase::waitInline() {
    if (m_work.running) {
        ThreadWait(m_work.handle);
        ThreadRelease(m_work.handle);
        m_work.running = 0;
        m_work.stop_flag = 0;
        m_work.finished = 0;
    }
}

void CThreadBase::RequestStop(int id) {
    (void)id;
    requestStopInline();
}

void CThreadBase::Wait(int id) {
    (void)id;
    waitInline();
}

inline CThreadBase::~CThreadBase() {
    requestStopInline();
    waitInline();
}

int CThreadBase::IsFinished(int id) {
    (void)id;
    if (!m_work.running) {
        return 1;
    }
    m_work.mutex.lockInline();
    int finished = m_work.finished;
    m_work.mutex.unlockInline();
    if (finished) {
        requestStopInline();
        waitInline();
        return 1;
    }
    return 0;
}

int CThreadBase::IsStop() {
    m_work.mutex.lockInline();
    int stop = m_work.stop_flag;
    m_work.mutex.unlockInline();
    return stop;
}

void CThreadBase::Start(int core_id, ThreadPriority priority, unsigned int stack_size) {
    (void)core_id;
    requestStopInline();
    waitInline();
    m_work.running = 1;
    m_work.stop_flag = 0;
    m_work.finished = 0;

    ThreadDesc desc;
    desc.name = "aoThread";
    desc.stack_size = stack_size;
    desc.unk0c = 0;
    desc.priority = priority;
    desc.affinity = 0;

    ThreadFunctor<CThreadBase>* functor = XG_NEW ThreadFunctor<CThreadBase>(this, &CThreadBase::threadProc, this);
    ThreadCreate(desc, core_thread_main, functor, m_work.handle);
}

unsigned int CThreadBase::threadProc(void* arg) {
    CThreadBase* self = static_cast<CThreadBase*>(arg);
    self->Run(nullptr);
    self->m_work.mutex.lockInline();
    self->m_work.finished = 1;
    self->m_work.mutex.unlockInline();
    return 0;
}

}  // namespace ao
}  // namespace XG
