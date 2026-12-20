#include "Job/Scheduler.h"
#include <string.h>

namespace XG {

template class Singleton<Job::Scheduler>;

namespace Job {

class JobItem {
public:
    unsigned char m_unk00[0x20];
    int m_deps;  // 0x20
};

extern void sub_1800d4050(Section* section);

namespace {

struct CriticalSectionGuard {
    CRITICAL_SECTION* cs;
    explicit CriticalSectionGuard(CRITICAL_SECTION* c) : cs(c) { EnterCriticalSection(cs); }
    ~CriticalSectionGuard() { LeaveCriticalSection(cs); }
};

struct IPushJobFunctor {
    virtual ~IPushJobFunctor() {}
    virtual void Invoke(JobItem* item) = 0;
};

struct PushJobFunctor : public IPushJobFunctor {
    explicit PushJobFunctor(Scheduler* s) : scheduler(s) {}
    virtual void Invoke(JobItem* item);
    Scheduler* scheduler;
};

static inline long long forEachReadyJob(Section& section, IPushJobFunctor& fn) {
    long long count = 0;
    for (std::list<JobItem*>::iterator it = section.m_jobs.begin(); it != section.m_jobs.end(); ++it) {
        if ((*it)->m_deps == 0) {
            fn.Invoke(*it);
            ++count;
        }
    }
    return count;
}

struct PA_Executer : public Scheduler::Executer {
    explicit PA_Executer(Scheduler* s) { m_unk08 = s; }
    virtual ~PA_Executer();
};

struct PA_Invoker : public Scheduler::Invoker {
    PA_Invoker() {}
    virtual ~PA_Invoker();
};

static __forceinline PA_Executer* getPAExecuter() {
    static PA_Executer s_executer(Scheduler::GetInstancePtr());
    return &s_executer;
}

static __forceinline PA_Invoker* getPAInvoker() {
    static PA_Invoker s_invoker;
    return &s_invoker;
}

}  // namespace

// ---- free functions ----

ISection* CreateSection(const char* name) { return Scheduler::GetInstancePtr()->CreateSection(name); }

void DeleteSection(const char* name) { Scheduler::GetInstancePtr()->DeleteSection(name); }

ISection* FindSection(const char* name) { return Scheduler::GetInstancePtr()->FindSection(name); }

void CleanupSection() { Scheduler::GetInstancePtr()->CleanupSection(); }

void SetThreadCallback(ThreadCallback callback) {
    Scheduler::WorkerDesc desc = Scheduler::GetInstancePtr()->GetWorkerDesc();
    desc.callback = callback;
    Scheduler::GetInstancePtr()->SetWorkerDesc(desc);
}

// ---- Scheduler ----

const Scheduler::WorkerDesc& Scheduler::GetWorkerDesc() const { return m_worker_desc; }

int Scheduler::IsRunning() const { return m_running != 0; }

ErrorCode Scheduler::Initialize() {
    m_running = 0;
    m_worker_desc = m_pending_desc;
    m_desc_dirty = 0;
    return kErrorCode_Success;
}

void Scheduler::Finalize() {
    releaseWorker();
    for (std::list<Section*>::iterator it = m_sections.begin(); it != m_sections.end(); ++it) {
        delete *it;
    }
    m_sections.clear();
}

ErrorCode Scheduler::Start() {
    if (m_desc_dirty) {
        m_desc_dirty = 0;
        m_worker_desc = m_pending_desc;
    }
    return createWorker(m_worker_desc);
}

void Scheduler::Stop() { releaseWorker(); }

void Scheduler::Update() {
    CleanupSection();
    if (m_desc_dirty) {
        m_desc_dirty = 0;
        releaseWorker();
        createWorker(m_pending_desc);
    }
}

void Scheduler::ExecuteSection(Section& section, int enable) {
    for (unsigned int i = 0; i < m_worker_count; ++i) m_workers[i].state = enable ? (int)i + 1 : -1;
    m_executer->Execute(section);
}

void Scheduler::DeleteSection(const char* name) {
    Section* section = FindSection(name);
    if (section) {
        EnterCriticalSection(&section->m_lock);
        section->m_deleted = 1;
        LeaveCriticalSection(&section->m_lock);
    }
}

Section* Scheduler::FindSection(const char* name) {
    for (std::list<Section*>::iterator it = m_sections.begin(); it != m_sections.end(); ++it)
        if (strcmp((*it)->GetName(), name) == 0) return *it;
    return nullptr;
}

void Scheduler::CleanupSection() {
    for (std::list<Section*>::iterator it = m_sections.begin(); it != m_sections.end();) {
        if ((*it)->m_deleted == 1) {
            delete *it;
            it = m_sections.erase(it);
        } else {
            ++it;
        }
    }
}

void Scheduler::SetWorkerDesc(const WorkerDesc& desc) {
    m_pending_desc = desc;
    m_desc_dirty = 1;
}

void Scheduler::SetExecuter(Executer* executer) { m_executer = executer ? executer : &m_default_executer; }

void Scheduler::SetInvoker(Invoker* invoker) { m_invoker = invoker ? invoker : &m_default_invoker; }

int Scheduler::trySteal(JobItem*& item, WorkerData& worker) {
    if (worker.state < 0) return 0;
    if (m_queues[static_cast<unsigned int>(worker.state) % m_worker_count].Steal(item)) {
        worker.state = static_cast<int>(worker.index) + 1;
        return 1;
    }
    ++worker.state;
    if (static_cast<unsigned int>(worker.state) % m_worker_count == worker.index) {
        worker.state = static_cast<int>(worker.index) + 1;
        return 0;
    }
    return 1;
}

void Scheduler::execute(Section& section) {
    PushJobFunctor push(this);
    long long ready_count = forEachReadyJob(section, push);

    size_t count = m_global_queue.size();
    if (count > m_worker_count) count = m_worker_count;
    for (size_t i = 0; i < count; ++i) {
        JobItem* item = nullptr;
        EnterCriticalSection(&m_queue_lock);
        if (!m_global_queue.empty()) {
            item = m_global_queue.front();
            m_global_queue.pop_front();
        }
        LeaveCriticalSection(&m_queue_lock);
        m_queues[i].Push(item);
    }

    if (ready_count > 0) {
        m_finished_workers = 0;
        m_running = 2;
        ReleaseSemaphore(m_start_sem->handle, static_cast<LONG>(m_worker_count), nullptr);
        SyncHandle* done = m_done_sem;
        for (int i = static_cast<int>(m_worker_count); i > 0; --i) {
            WaitForSingleObject(done->handle, INFINITE);
        }
        {
            CriticalSectionGuard lock(&m_queue_lock);
            m_global_queue.clear();
        }
    }

    sub_1800d4050(&section);
}

// ---- profiling stats ----

struct PA_Stats {
    unsigned char data[0x12000];
    unsigned long long unk12000;
    unsigned int unk12008;
    unsigned int worker_count;
    LARGE_INTEGER start_time;
    unsigned long long unk12018;
};

struct PA_StatsBuffer {
    PA_Stats stats[2];
    unsigned int current;
};

extern PA_StatsBuffer g_pa_buffer;  // dat_1805d3dc0 (current at dat_1805f7e00)

XGCORE_API PA_Stats& PA_GetCurrentStats() { return g_pa_buffer.stats[g_pa_buffer.current]; }

XGCORE_API const PA_Stats& PA_GetStats() { return g_pa_buffer.stats[g_pa_buffer.current == 0]; }

void PA_SendSignal(int signal) {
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
        st.unk12000 = 0;
        st.unk12008 = 0;
        st.worker_count = Scheduler::GetInstancePtr()->GetWorkerDesc().count;
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t);
        st.unk12018 = 0;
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
