#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/Singleton.h"
#include <windows.h>
#include <deque>
#include <list>
#include <string>

namespace XG {
namespace Job {

enum ThreadEventType { };
typedef void (*ThreadCallback)(ThreadEventType type, unsigned int index);

class JobItem;
struct IPushJobFunctor;

class XGCORE_API ISection {
public:
    virtual ~ISection();
#ifndef XGCORE_EXPORTS
    virtual void Execute() = 0;  // [1] +0x08
    virtual void vf02() = 0;     // [2] +0x10
    virtual void vf03() = 0;     // [3] +0x18
    virtual void vf04() = 0;     // [4] +0x20
    virtual void Pause() = 0;    // [5] +0x28
    virtual void Resume() = 0;   // [6] +0x30
#endif
};

// A named group of jobs. Deleting one only marks it; Scheduler::CleanupSection frees it.
class XGCORE_API Section : public ISection {
public:
    enum { STATE_READY = 0, STATE_DELETED = 1, STATE_PAUSED = 2 };

    virtual ~Section();
    virtual void vf01();
    virtual void vf02();
    virtual void CallJob(JobItem* item);  // [3] calls slot 5 of the job
    virtual void Clear();                 // [4] deletes all jobs
    virtual void Pause();                 // [5] only a ready one
    virtual void Resume();                // [6] only a paused one
    virtual void vf07();
    virtual const char* GetName() const;  // [8]

    void RemoveFinishedJobs();  // sub_1800d4050

    unsigned char m_unk08[0x08];
    std::list<JobItem*> m_jobs;   // 0x10
    std::string m_name;           // 0x20
    int m_state;                  // 0x40
    CRITICAL_SECTION m_lock;      // 0x48
};

class XGCORE_API Scheduler : public Singleton<Scheduler> {
public:
    class XGCORE_API Executer {
    public:
        virtual void vf00();
        virtual void Execute(Section& section);  // [1]
        void* m_unk08;
    };

    class XGCORE_API Invoker {
    public:
        virtual void vf00();
        virtual void Invoke(JobItem* item, IPushJobFunctor& push);  // [1] runs the job
    };

    struct WorkerDesc {
        unsigned int count;          // 0x00
        unsigned int unk04;
        unsigned long long unk08;
        unsigned long long unk10;
        ThreadCallback callback;     // 0x18
    };

    struct WorkerData {
        unsigned int index;          // 0x00
        int state;                   // 0x04  worker index + 1 while running a section, -1 idle
        HANDLE thread;               // 0x08
    };

    // The jobs of one worker: it takes them from the tail, others from the head.
    // GUESS: names of the fields and of Pop.
    struct WorkQueue {
        WorkQueue();
        virtual ~WorkQueue();

        CRITICAL_SECTION m_lock;      // 0x08
        JobItem** m_items;            // 0x30
        volatile unsigned int m_head;  // 0x38
        volatile unsigned int m_tail;  // 0x3c
        unsigned int m_mask;          // 0x40

        int Steal(JobItem*& item);
        void Push(JobItem* const& item);
        int Pop(JobItem*& item);
    };

    // The jobs that belong to no worker yet.
    struct JobQueue {
        void Push(JobItem* const& item);

        CRITICAL_SECTION m_lock;       // 0x00
        std::deque<JobItem*> m_items;  // 0x28
    };

    struct SyncHandle {
        void Release(int count) { ReleaseSemaphore(handle, count, nullptr); }

        HANDLE handle;
    };

    Scheduler();
    virtual ~Scheduler();

    ErrorCode Initialize();
    void Finalize();
    ErrorCode Start();
    void Stop();
    void Update();
    void ExecuteSection(Section& section, int enable);
    Section* CreateSection(const char* name);
    void DeleteSection(const char* name);
    Section* FindSection(const char* name);
    void CleanupSection();
    const WorkerDesc& GetWorkerDesc() const;
    void SetWorkerDesc(const WorkerDesc& desc);
    void SetExecuter(Executer* executer);
    void SetInvoker(Invoker* invoker);
    int IsRunning() const;

private:
    friend struct PA_Executer;

    ErrorCode createWorker(const WorkerDesc& desc);
    void releaseWorker();
    int worker_main(void* arg);
    int trySteal(JobItem*& item, WorkerData& worker);
    void execute(Section& section);

public:
    std::list<Section*> m_sections;     // 0x08
    Executer m_default_executer;        // 0x18
    Invoker m_default_invoker;          // 0x28
    Executer* m_executer;               // 0x30
    Invoker* m_invoker;                 // 0x38
    JobQueue m_global_queue;            // 0x40
    WorkQueue* m_queues;                // 0x90
    WorkerDesc m_worker_desc;           // 0x98
    WorkerDesc m_pending_desc;          // 0xb8
    int m_desc_dirty;                   // 0xd8
    unsigned int m_worker_count;        // 0xdc
    WorkerData* m_workers;              // 0xe0
    SyncHandle* m_start_sem;            // 0xe8
    SyncHandle* m_done_sem;             // 0xf0
    SyncHandle* m_sync_sem;             // 0xf8
    volatile int m_finished_workers;    // 0x100
    volatile int m_running;             // 0x104
};

XGCORE_API ISection* CreateSection(const char* name);
XGCORE_API void DeleteSection(const char* name);
XGCORE_API ISection* FindSection(const char* name);
XGCORE_API void CleanupSection();
XGCORE_API void SetThreadCallback(ThreadCallback callback);
XGCORE_API void PA_SendSignal(int signal);

#ifdef XGCORE_EXPORTS
// One run of a job. GUESS: all names of the profiler.
struct PA_JobRecord {
    long long start;             // 0x00
    long long end;               // 0x08
    unsigned char m_unk10[0x0c];
    int worker;                  // 0x1c
};

// One round of a section.
struct PA_SectionRecord {
    long long start;           // 0x00
    long long end;             // 0x08
    char name[0x20];           // 0x10
    PA_JobRecord* jobs;        // 0x30
    unsigned int job_count;    // 0x38  that ran in the round
    unsigned int other_count;  // 0x3c  jobs left in the section - job_count + deleted jobs
};

struct PA_Stats {
    enum { MAX_JOBS = 0x800, MAX_SECTIONS = 0x80 };

    PA_JobRecord jobs[MAX_JOBS];
    PA_SectionRecord sections[MAX_SECTIONS];  // 0x10000
    union {
        unsigned long long job_counts;        // 0x12000
        struct {
            unsigned int job_count;           // 0x12000
            unsigned int deleted_count;       // 0x12004  jobs in state 3
        };
    };
    unsigned int section_count;               // 0x12008
    unsigned int worker_count;
    LARGE_INTEGER start_time;
    unsigned long long section_time;          // 0x12018  sum over all rounds
};
static_assert(sizeof(PA_Stats) == 0x12020, "PA_Stats size");

struct PA_StatsBuffer {
    PA_Stats stats[2];
    unsigned int current;
};

extern PA_StatsBuffer g_pa_buffer;  // dat_1805d3dc0 (current at dat_1805f7e00)
#endif

}  // namespace Job
}  // namespace XG
