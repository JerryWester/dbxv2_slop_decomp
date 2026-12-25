#include "Job/SchedulerImpl.h"
#include <string.h>

namespace XG {

template class Singleton<Job::Scheduler>;

namespace Job {

class JobItem {
public:
    virtual ~JobItem();
    unsigned char m_unk08[0x18];
    int m_state;  // 0x20  0: ready, 2: skipped by the workers, 3: deleted after it ran
};
static_assert(sizeof(Scheduler::WorkQueue) == 0x48, "WorkQueue size");

struct IPushJobFunctor {
    virtual ~IPushJobFunctor() {}
    virtual void Invoke(JobItem* item) = 0;
};

extern void sub_1800d4050(Section* section);

namespace {

struct CriticalSectionGuard {
    CRITICAL_SECTION* cs;
    explicit CriticalSectionGuard(CRITICAL_SECTION* c) : cs(c) { EnterCriticalSection(cs); }
    ~CriticalSectionGuard() { LeaveCriticalSection(cs); }
};

struct PushJobFunctor : public IPushJobFunctor {
    explicit PushJobFunctor(Scheduler* s) : scheduler(s) {}
    virtual void Invoke(JobItem* item);
    Scheduler* scheduler;
};

// Gives a job that a job creates to the queue of the worker that runs it.
struct WorkerPushFunctor : public IPushJobFunctor {
    WorkerPushFunctor(Scheduler* s, unsigned int i) : scheduler(s), index(i) {}
    virtual void Invoke(JobItem* item);
    Scheduler* scheduler;
    unsigned int index;
};

static inline long long forEachReadyJob(Section& section, IPushJobFunctor& fn) {
    long long count = 0;
    for (std::list<JobItem*>::iterator it = section.m_jobs.begin(); it != section.m_jobs.end(); ++it) {
        if ((*it)->m_state == 0) {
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

inline int Scheduler::WorkQueue::Pop(JobItem*& item) {
    if (m_head >= m_tail) return 0;
    unsigned int tail = m_tail - 1;
    _InterlockedExchange(reinterpret_cast<volatile long*>(&m_tail), tail);
    if (m_head <= tail) {
        item = m_items[tail & m_mask];
        return 1;
    }
    CriticalSectionGuard lock(&m_lock);
    if (m_head <= tail) {
        item = m_items[tail & m_mask];
        return 1;
    }
    m_tail = tail + 1;
    return 0;
}

// Thread of one worker. A round starts with m_running 2 and ends when every
// worker has run out of jobs; the last one sets m_running to 1.
int Scheduler::worker_main(void* arg) {
    WorkerData& worker = *static_cast<WorkerData*>(arg);
    WorkQueue& queue = m_queues[worker.index];
    WorkerPushFunctor push(this, worker.index);
    if (m_worker_desc.callback) m_worker_desc.callback(static_cast<ThreadEventType>(0), worker.index);
    for (;;) {
        WaitForSingleObject(m_start_sem->handle, INFINITE);
        if (m_running == 0) {
            if (m_worker_desc.callback) m_worker_desc.callback(static_cast<ThreadEventType>(1), worker.index);
            return 0;
        }
        int global_empty = 0;
        while (m_running != 1) {
            JobItem* item = nullptr;
            JobItem* stolen = nullptr;
            if (!queue.Pop(item)) {
                if (!global_empty) {
                    EnterCriticalSection(&m_queue_lock);
                    if (m_global_queue.empty()) {
                        LeaveCriticalSection(&m_queue_lock);
                        global_empty = 1;
                    } else {
                        item = m_global_queue.front();
                        m_global_queue.pop_front();
                        LeaveCriticalSection(&m_queue_lock);
                    }
                } else {
                    if (!trySteal(stolen, worker)) {
                        if (static_cast<unsigned int>(_InterlockedExchangeAdd(
                                reinterpret_cast<volatile long*>(&m_finished_workers), 1)) < m_worker_count - 1) {
                            WaitForSingleObject(m_sync_sem->handle, INFINITE);
                        } else {
                            m_running = 1;
                            ReleaseSemaphore(m_sync_sem->handle, m_worker_count - 1, nullptr);
                        }
                    }
                    item = stolen;
                }
            }
            if (item && item->m_state != 2) {
                m_invoker->Invoke(item, push);
                if (item->m_state == 3) delete item;
            }
        }
        ReleaseSemaphore(m_done_sem->handle, 1, nullptr);
    }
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
        PA_FlipStats();
        break;
    }
}

}  // namespace Job
}  // namespace XG
