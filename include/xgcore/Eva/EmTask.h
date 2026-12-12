#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmTask;
struct EmTaskHandle_t;

// Creation parameters of a task system (GUESS: name).
struct EmTaskSystemDesc {
    int capacity;          // 0x00  up to 0x400 tasks
    int work_size;         // 0x04  per task
    int system_work_size;  // 0x08
    int alignment;         // 0x0c  8, 16, 32, 64 or 128
    int profile;           // 0x10  measure the time of each task
};

struct EmTaskSystemInfo {
    const char* name;      // 0x00
    unsigned int handle;   // 0x08
    int task_count;        // 0x0c
    int capacity;          // 0x10
    int system_work_size;  // 0x14
    int work_size;         // 0x18
    unsigned int time;     // 0x1c  performance counter ticks of the last run
    unsigned int max_time; // 0x20
};

struct EmTaskInfo {
    const char* name;      // 0x00
    unsigned int group;    // 0x08
    const char* owner;     // 0x10
    unsigned int context;  // 0x18
    unsigned int priority; // 0x1c
    unsigned int time;     // 0x20
    unsigned int max_time; // 0x24
    unsigned int handle;   // 0x28
};

// Names the owner of the tasks whose group has every bit of the mask.
struct EmTaskOwnerInfo {
    unsigned int mask;     // 0x00
    const char* name;      // 0x08
};

// Callback object owned by the task system.
class IEmTaskFunctor {
public:
    virtual ~IEmTaskFunctor() {}
    virtual void Invoke(EmTask& task) = 0;  // [1] GUESS name
    virtual int IsValid() const = 0;        // [2] GUESS name
};

// An 8-byte abstract interface, implemented by one class in EmTask.cpp.
// GUESS: slot names, and "context" for the second task word the filters test.
class XGCORE_API IEmTaskSystem {
public:
    // How a task's group and context are compared with the given masks.
    enum EmTaskGroupEval {
        kGroupEval_Any = 0,      // any context bit
        kGroupEval_All = 1,      // every context bit
        kGroupEval_None = 2,     // no context bit
        kGroupEval_NotAll = 3,   // some context bit missing
        kGroupEval_Ignore = 4,   // group only
    };

    virtual ~IEmTaskSystem() {}
    virtual void Uninstantiate() = 0;  // [1] GUESS name
    // Render submission uses an EmTask return buffer.
    virtual EmTask CreateTask(int priority, int group, int context) = 0;
    virtual void ReleaseTask(EmTask& task) = 0;                                // [3]
    virtual void ReleaseGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval) = 0;  // [4]
    // Priorities from begin up to, but not including, end.
    virtual void ReleasePriority(unsigned int begin, unsigned int end, unsigned int group) = 0;     // [5]
    virtual void SetName(const char* name) = 0;                                // [6]
    virtual void SetTaskName(EmTask& task, const char* name) = 0;              // [7]
    virtual void SetProcedureFunctor(EmTask& task, IEmTaskFunctor* functor) = 0;   // [8]
    virtual void SetDestructorFunctor(EmTask& task, IEmTaskFunctor* functor) = 0;  // [9]
    virtual const char* GetTaskName(EmTask& task) const = 0;                   // [10]
    virtual const char* GetName() const = 0;                                   // [11]
    virtual int GetCapacity() const = 0;                                       // [12]
    virtual int GetTaskCount() const = 0;                                      // [13]
    virtual void* GetWork(EmTask& task) = 0;                                   // [14]
    virtual void* GetSystemWork() = 0;                                         // [15]
    virtual int GetWorkSize() = 0;                                             // [16]
    virtual int GetSystemWorkSize() = 0;                                       // [17]
    virtual void PauseGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) = 0;   // [18]
    virtual void ResumeGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred) = 0;  // [19]
    virtual void SetDelay(EmTask& task, short delay, int deferred) = 0;        // [20]
    virtual void SetDelayGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, short delay,
                               int deferred) = 0;                              // [21]
    virtual void SetDelayPriority(unsigned int begin, unsigned int end, unsigned int group, short delay,
                                  int deferred) = 0;                           // [22]
    virtual void Flush() = 0;  // [23] GUESS name: runs every task once
    virtual void FlushGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int update) = 0;  // [24]
    virtual void GetInfo(EmTaskSystemInfo* info) const = 0;                    // [25]

    static IEmTaskSystem* Instantiate(const char* name, int line, const char* file, const void* desc);
    static void SetTaskOwnerList(const EmTaskOwnerInfo* owners, int count);
    static int GetTaskSystemCount();
    static unsigned int GetTaskSystemHandle(int index);
    static void GetTaskSystemInfo(unsigned int handle, EmTaskSystemInfo* info);
    static void GetTaskInfo(unsigned int handle, int index, EmTaskInfo* info);

    void SetProcedure(EmTask& task, void (*procedure)(EmTask& task));
    void SetDestructor(EmTask& task, void (*destructor)(EmTask& task));
    void CancelDelay(EmTask& task, int deferred);
    void CancelDelayGroup(unsigned int group, unsigned int context, EmTaskGroupEval eval, int deferred);
    void CancelDelayPriority(unsigned int begin, unsigned int end, unsigned int group, int deferred);
};

// A task, owned by its system. The caller's work area follows it.
struct EmTaskData {
    enum State { kState_Free = 0, kState_Active = 1, kState_Released = 2 };
    enum Pause { kPause_None = 0, kPause_Pausing = 1, kPause_Paused = 2, kPause_Resuming = 3 };

    unsigned int guard_begin;        // 0x00
    unsigned int group;              // 0x04
    unsigned int context;            // 0x08
    unsigned int priority;           // 0x0c  lists are sorted by it, ascending
    short next_delay;                // 0x10  runs to skip, copied to delay before each run
    short delay;                     // 0x12
    IEmTaskFunctor* procedure;       // 0x18
    IEmTaskFunctor* destructor;      // 0x20
    EmTaskData* prev;                // 0x28
    EmTaskData* next;                // 0x30
    union {
        unsigned int handle;         // 0x38
        struct {
            unsigned int serial : 12;  // incremented when the task is freed
            unsigned int index : 10;
            unsigned int system : 10;  // handle of the owning system
        };
    };
    unsigned int unk3c;
    int state;                       // 0x40
    int pause;                       // 0x44
    void* work;                      // 0x48
    unsigned int time;               // 0x50
    unsigned int max_time;           // 0x54
    char name[0x20];                 // 0x58
    unsigned int guard_end;          // 0x78
};

class XGCORE_API EmTask {
public:
    EmTask();
    EmTask& operator=(EmTaskHandle_t* const handle);
    EmTask& operator=(const EmTask& other);
    int operator==(const EmTask& other);
    int operator==(EmTaskHandle_t* const handle);
    int operator!=(const EmTask& other);
    int operator!=(EmTaskHandle_t* const handle);

    void Release();
    void SetName(const char* name);
    void SetProcedure(void (*procedure)(EmTask& task));
    void SetDestructor(void (*destructor)(EmTask& task));
    void* GetWork();
    int GetWorkSize();
    void* GetSystemWork();
    int GetSystemWorkSize();
    void SetDelay(short delay, int deferred);
    void CancelDelay(int deferred);

private:
    IEmTaskSystem* getTaskSystem();
    void setProcedure(IEmTaskFunctor* functor);
    void setDestructor(IEmTaskFunctor* functor);

public:
    EmTaskData* m_data;  // 0x00
};

}  // namespace Eva
}  // namespace XG
