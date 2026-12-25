#include "Job/SchedulerImpl.h"
#include <string.h>

namespace XG {

template class Singleton<Job::Scheduler>;

namespace Job {

// What a job runs. GUESS: the name.
struct IJobFunctor {
    virtual ~IJobFunctor() {}
    virtual void Invoke(JobItem* item) = 0;
};

class JobItem {
public:
    virtual ~JobItem();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();

    IJobFunctor* m_functor;   // 0x08
    unsigned char m_unk10[0x08];
    IPushJobFunctor* m_push;  // 0x18  set while the job runs
    int m_state;              // 0x20  0: ready, 2: finished, 3: deleted after it ran
};
static_assert(sizeof(Scheduler::WorkQueue) == 0x48, "WorkQueue size");

// Handed to a running job, which can add others with it.
struct IPushJobFunctor {
    virtual ~IPushJobFunctor() {}
    virtual int GetWorkerIndex() const = 0;
    virtual void Invoke(JobItem* item) = 0;
};

namespace {

struct CriticalSectionGuard {
    CRITICAL_SECTION* cs;
    explicit CriticalSectionGuard(CRITICAL_SECTION* c) : cs(c) { EnterCriticalSection(cs); }
    ~CriticalSectionGuard() { LeaveCriticalSection(cs); }
};

inline bool exchangeIfEqual(volatile int* value, int expected, int desired) {
    return _InterlockedCompareExchange(reinterpret_cast<volatile long*>(value), desired, expected) == expected;
}

struct TryCriticalSectionGuard {
    CRITICAL_SECTION* cs;
    int locked;
    explicit TryCriticalSectionGuard(CRITICAL_SECTION* c) : cs(c), locked(TryEnterCriticalSection(c)) {}
    ~TryCriticalSectionGuard() {
        if (locked) LeaveCriticalSection(cs);
    }
};

}  // namespace

struct IReadyJobFunctor {
    virtual ~IReadyJobFunctor() {}
    virtual void Invoke(JobItem* item) = 0;
};

struct PushJobFunctor : public IReadyJobFunctor {
    explicit PushJobFunctor(Scheduler* s) : scheduler(s) {}
    virtual void Invoke(JobItem* item);
    Scheduler* scheduler;
};

inline void Scheduler::JobQueue::Push(JobItem* const& item) {
    CriticalSectionGuard lock(&m_lock);
    m_items.push_back(item);
}

void PushJobFunctor::Invoke(JobItem* item) { scheduler->m_global_queue.Push(item); }

// Gives a job that a job creates to the queue of the worker that runs it.
struct WorkerPushFunctor : public IPushJobFunctor {
    WorkerPushFunctor(Scheduler* s, unsigned int i) : scheduler(s), index(i) {}
    virtual int GetWorkerIndex() const { return index; }
    virtual void Invoke(JobItem* item);
    // Wakes one worker that has run out of jobs.
    void Wake() {
        const int finished = scheduler->m_finished_workers;
        if (finished && exchangeIfEqual(&scheduler->m_finished_workers, finished, finished - 1)) {
            scheduler->m_sync_sem->Release(1);
        }
    }
    Scheduler* scheduler;
    unsigned int index;
};

void WorkerPushFunctor::Invoke(JobItem* item) {
    scheduler->m_queues[index].Push(item);
    Wake();
}

// A job that calls the function of the threads. GUESS: the class.
class ThreadCallbackJob {
public:
    virtual ~ThreadCallbackJob();
    virtual void vf01();
    virtual unsigned int GetIndex();        // [2]
    virtual ThreadCallback GetCallback();  // [3]

    void Call();
};

void ThreadCallbackJob::Call() {
    ThreadCallback callback = GetCallback();
    if (callback) callback(static_cast<ThreadEventType>(2), GetIndex());
}

namespace {

static inline long long forEachReadyJob(Section& section, IReadyJobFunctor& fn) {
    long long count = 0;
    for (std::list<JobItem*>::iterator it = section.m_jobs.begin(); it != section.m_jobs.end(); ++it) {
        if ((*it)->m_state == 0) {
            fn.Invoke(*it);
            ++count;
        }
    }
    return count;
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

// ---- Section ----

Section::~Section() {
    Clear();
    DeleteCriticalSection(&m_lock);
}

void Section::CallJob(JobItem* item) {
    CriticalSectionGuard lock(&m_lock);
    item->vf05();
}

void Section::Clear() {
    for (std::list<JobItem*>::iterator it = m_jobs.begin(); it != m_jobs.end(); ++it) delete *it;
    m_jobs.clear();
}

void Section::Pause() {
    CriticalSectionGuard lock(&m_lock);
    if (m_state == STATE_READY) m_state = STATE_PAUSED;
}

void Section::Resume() {
    CriticalSectionGuard lock(&m_lock);
    if (m_state == STATE_PAUSED) m_state = STATE_READY;
}

void Section::RemoveFinishedJobs() {
    for (std::list<JobItem*>::iterator it = m_jobs.begin(); it != m_jobs.end();) {
        if ((*it)->m_state == 2) {
            delete *it;
            it = m_jobs.erase(it);
        } else {
            ++it;
        }
    }
}

// ---- Scheduler ----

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

// inline here: the functions above contain these four, others call them.
inline void Scheduler::DeleteSection(const char* name) {
    Section* section = FindSection(name);
    if (section) {
        EnterCriticalSection(&section->m_lock);
        section->m_state = Section::STATE_DELETED;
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
        if ((*it)->m_state == Section::STATE_DELETED) {
            delete *it;
            it = m_sections.erase(it);
        } else {
            ++it;
        }
    }
}

inline void Scheduler::SetWorkerDesc(const WorkerDesc& desc) {
    m_pending_desc = desc;
    m_desc_dirty = 1;
}

inline void Scheduler::SetExecuter(Executer* executer) { m_executer = executer ? executer : &m_default_executer; }

inline void Scheduler::SetInvoker(Invoker* invoker) { m_invoker = invoker ? invoker : &m_default_invoker; }

inline int Scheduler::trySteal(JobItem*& item, WorkerData& worker) {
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

Scheduler::WorkQueue::WorkQueue() {
    InitializeCriticalSectionAndSpinCount(&m_lock, 0);
    m_items = nullptr;
    m_head = 0;
    m_tail = 0;
    m_mask = 0;
}

int Scheduler::WorkQueue::Steal(JobItem*& item) {
    if (m_head >= m_tail) return 0;
    TryCriticalSectionGuard lock(&m_lock);
    if (lock.locked) {
        const unsigned __int64 head =
            static_cast<unsigned int>(_InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&m_head), 1));
        if (head < m_tail) {
            item = m_items[head & m_mask];
            return 1;
        }
        m_head = static_cast<unsigned int>(head);
    }
    return 0;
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
                    EnterCriticalSection(&m_global_queue.m_lock);
                    if (m_global_queue.m_items.empty()) {
                        LeaveCriticalSection(&m_global_queue.m_lock);
                        global_empty = 1;
                    } else {
                        item = m_global_queue.m_items.front();
                        m_global_queue.m_items.pop_front();
                        LeaveCriticalSection(&m_global_queue.m_lock);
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

    size_t count = m_global_queue.m_items.size();
    if (count > m_worker_count) count = m_worker_count;
    for (size_t i = 0; i < count; ++i) {
        JobItem* item = nullptr;
        EnterCriticalSection(&m_global_queue.m_lock);
        if (!m_global_queue.m_items.empty()) {
            item = m_global_queue.m_items.front();
            m_global_queue.m_items.pop_front();
        }
        LeaveCriticalSection(&m_global_queue.m_lock);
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
            CriticalSectionGuard lock(&m_global_queue.m_lock);
            m_global_queue.m_items.clear();
        }
    }

    section.RemoveFinishedJobs();
}

// ---- profiling stats ----

inline long long getTime() {
    LARGE_INTEGER time;
    QueryPerformanceCounter(&time);
    return time.QuadPart;
}

// Takes the next free place of a list.
template <typename T>
inline T& takePlace(T* list, unsigned int& count) {
    const unsigned int index = _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&count), 1);
    return list[index];
}

// Runs a job like the normal invoker and records when, as long as there is room.
void PA_Invoker::Invoke(JobItem* item, IPushJobFunctor& push) {
    PA_Stats& stats = g_pa_buffer.stats[g_pa_buffer.current];
    if (stats.job_count >= PA_Stats::MAX_JOBS) {
        item->m_push = &push;
        item->m_functor->Invoke(item);
        return;
    }
    PA_JobRecord& record = takePlace(stats.jobs, stats.job_count);
    if (item->m_state == 3) _InterlockedIncrement(reinterpret_cast<volatile long*>(&stats.deleted_count));
    record.worker = push.GetWorkerIndex();
    record.start = getTime();
    item->m_push = &push;
    item->m_functor->Invoke(item);
    record.end = getTime();
}

// Runs a round of a section and records its time and the number of its jobs.
void PA_Executer::Execute(Section& section) {
    PA_Stats& stats = g_pa_buffer.stats[g_pa_buffer.current];
    if (stats.section_count >= PA_Stats::MAX_SECTIONS) {
        static_cast<Scheduler*>(m_unk08)->execute(section);
        return;
    }
    PA_SectionRecord& record = takePlace(stats.sections, stats.section_count);
    const unsigned int first_job = stats.job_count;
    const unsigned int first_deleted = stats.deleted_count;
    const long long start = getTime();
    static_cast<Scheduler*>(m_unk08)->execute(section);
    const long long end = getTime();
    const unsigned int jobs = stats.job_count - first_job;
    const unsigned int deleted = stats.deleted_count - first_deleted;
    stats.section_time += end - start;
    strncpy(record.name, section.GetName(), sizeof(record.name));
    record.name[sizeof(record.name) - 1] = '\0';
    record.start = start;
    record.end = end;
    record.job_count = jobs;
    record.other_count = static_cast<unsigned int>(section.m_jobs.size()) - jobs + deleted;
    // The game indexes with the number of jobs, not with the first one of the round.
    if (jobs) {
        record.jobs = &stats.jobs[jobs];
    } else {
        record.jobs = nullptr;
    }
}

XGCORE_API PA_Stats& PA_GetCurrentStats() { return g_pa_buffer.stats[g_pa_buffer.current]; }

XGCORE_API const PA_Stats& PA_GetStats() { return g_pa_buffer.stats[g_pa_buffer.current == 0]; }

}  // namespace Job
}  // namespace XG
