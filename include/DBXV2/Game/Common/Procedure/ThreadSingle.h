#pragma once
#include "XG/Monitor.h"
#include "XG/Thread.h"

namespace XG { namespace Game { namespace Common { namespace Procedure {

// RTTI identifies an independent two-slot procedure root, not SingleBase.
// Control-method names and the void callback spelling remain inferred.
class ThreadSingle {
public:
    ThreadSingle();
    virtual ~ThreadSingle() { StopInline(); }
    virtual void vf01() = 0;

    int IsFinished();
    int IsStop();
    void Start(ThreadPriority priority, unsigned int stack_size);
    void Stop();

private:
    // The same stop sequence is embedded in destruction and restart, while
    // IsFinished uses the separate Stop entry point.
    void StopInline() {
        if (m_running10) {
            m_monitor20.Lock();
            m_stop14 = 1;
            m_monitor20.Unlock();
            ThreadWait(m_thread08);
            ThreadRelease(m_thread08);
            m_thread08 = nullptr;
            m_running10 = 0;
            m_stop14 = 0;
            m_finished18 = 1;
        }
    }
    unsigned int ThreadMain(void* argument);

    void* m_thread08;
    int m_running10;
    int m_stop14;
    int m_finished18;
    unsigned char m_padding1c[4];
    Monitor m_monitor20;
};
static_assert(sizeof(ThreadSingle) == 0x48, "reviewed thread/monitor working layout");

} } } }  // namespace XG::Game::Common::Procedure
