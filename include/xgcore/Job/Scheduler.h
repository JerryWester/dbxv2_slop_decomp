#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/Singleton.h"
#include <windows.h>
#include <list>

namespace XG {
namespace Job {

enum ThreadEventType { };
typedef void (*ThreadCallback)(ThreadEventType type, unsigned int index);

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
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual const char* GetName() const;  // [8]

    unsigned char m_unk08[0x38];
    int m_deleted;                // 0x40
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
    };

    struct WorkerDesc {
        unsigned int count;          // 0x00
        unsigned int unk04;
        unsigned long long unk08;
        unsigned long long unk10;
        ThreadCallback callback;     // 0x18
    };

    struct WorkerData {
        unsigned int unk00;
        int state;                   // 0x04  worker index + 1 while running a section, -1 idle
        unsigned long long unk08;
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
    ErrorCode createWorker(const WorkerDesc& desc);
    void releaseWorker();

public:
    std::list<Section*> m_sections;     // 0x08
    Executer m_default_executer;        // 0x18
    Invoker m_default_invoker;          // 0x28
    Executer* m_executer;               // 0x30
    Invoker* m_invoker;                 // 0x38
    unsigned char m_unk40[0x58];
    WorkerDesc m_worker_desc;           // 0x98
    WorkerDesc m_pending_desc;          // 0xb8
    int m_desc_dirty;                   // 0xd8
    unsigned int m_worker_count;        // 0xdc
    WorkerData* m_workers;              // 0xe0
    unsigned char m_unke8[0x1c];
    volatile int m_running;             // 0x104
};

XGCORE_API ISection* CreateSection(const char* name);
XGCORE_API void DeleteSection(const char* name);
XGCORE_API ISection* FindSection(const char* name);
XGCORE_API void CleanupSection();
XGCORE_API void SetThreadCallback(ThreadCallback callback);

}  // namespace Job
}  // namespace XG
