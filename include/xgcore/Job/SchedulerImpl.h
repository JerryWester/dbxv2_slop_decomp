#pragma once
// Expanded by the game in FrameworkCore::vf04 (0x1800c0650), vf06
// (0x1800c0b30) and 0x1800c0810, for xgcore only. They are still exported.
#include "Job/Scheduler.h"
#include <string.h>

namespace XG {
namespace Job {

inline const Scheduler::WorkerDesc& Scheduler::GetWorkerDesc() const { return m_worker_desc; }

inline void Scheduler::Stop() { releaseWorker(); }

inline void Scheduler::Update() {
    CleanupSection();
    if (m_desc_dirty) {
        m_desc_dirty = 0;
        releaseWorker();
        createWorker(m_pending_desc);
    }
}

struct PA_Executer : public Scheduler::Executer {
    explicit PA_Executer(Scheduler* s) { m_unk08 = s; }
    virtual ~PA_Executer();
    virtual void Execute(Section& section);
};

struct PA_Invoker : public Scheduler::Invoker {
    PA_Invoker() {}
    virtual ~PA_Invoker();
    virtual void Invoke(JobItem* item, IPushJobFunctor& push);
};

static __forceinline PA_Executer* getPAExecuter() {
    static PA_Executer s_executer(Scheduler::GetInstancePtr());
    return &s_executer;
}

static __forceinline PA_Invoker* getPAInvoker() {
    static PA_Invoker s_invoker;
    return &s_invoker;
}

inline void PA_SendSignal(int signal) {
    switch (signal) {
    case 0: {
        PA_Executer* executer = getPAExecuter();
        PA_Invoker* invoker = getPAInvoker();
        Scheduler::GetInstancePtr()->SetExecuter(executer);
        Scheduler::GetInstancePtr()->SetInvoker(invoker);
        break;
    }
    case 1:
        Scheduler::GetInstancePtr()->SetExecuter(nullptr);
        Scheduler::GetInstancePtr()->SetInvoker(nullptr);
        break;
    case 2:
        memset(&g_pa_buffer, 0, sizeof(g_pa_buffer));
        break;
    case 3: {
        PA_Stats& st = g_pa_buffer.stats[g_pa_buffer.current];
        st.job_counts = 0;
        st.section_count = 0;
        st.worker_count = Scheduler::GetInstancePtr()->GetWorkerDesc().count;
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t);
        st.section_time = 0;
        st.start_time = t;
        break;
    }
    case 4:
        g_pa_buffer.current = (g_pa_buffer.current == 0);
        break;
    }
}

}  // namespace Job
}  // namespace XG
