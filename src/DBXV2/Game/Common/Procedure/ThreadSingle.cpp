#include "Game/Common/Procedure/ThreadSingle.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Common { namespace Procedure {

ThreadSingle::ThreadSingle() : m_monitor20(0) {
    m_finished18 = 1;
    m_thread08 = nullptr;
    m_running10 = 0;
    m_stop14 = 0;
}

int ThreadSingle::IsFinished() {
    if (!m_running10) return 1;
    m_monitor20.Lock();
    int finished = m_finished18;
    m_monitor20.Unlock();
    if (finished) {
        Stop();
        return 1;
    }
    return 0;
}

int ThreadSingle::IsStop() {
    m_monitor20.Lock();
    int stop = m_stop14;
    m_monitor20.Unlock();
    return stop;
}

void ThreadSingle::Start(ThreadPriority priority, unsigned int stack_size) {
    StopInline();
    m_running10 = 1;
    m_stop14 = 0;
    m_finished18 = 0;

    ThreadDesc desc;
    desc.name = "ThreadSingle";
    desc.stack_size = stack_size;
    desc.unk0c = 0;
    desc.priority = priority;
    desc.affinity = 0;
    IThreadFunctor* functor = XG_NEW ThreadFunctor<ThreadSingle>(this, &ThreadSingle::ThreadMain, this);
    ThreadCreate(desc, core_thread_main, functor, m_thread08);
}

void ThreadSingle::Stop() {
    StopInline();
}

unsigned int ThreadSingle::ThreadMain(void* argument) {
    static_cast<ThreadSingle*>(argument)->vf01();
    m_monitor20.Lock();
    m_finished18 = 1;
    m_monitor20.Unlock();
    return 0;
}

} } } }  // namespace XG::Game::Common::Procedure
