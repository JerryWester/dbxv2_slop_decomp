#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmTask;
class IEmTaskFunctor;
struct EmTaskHandle_t;
struct EmTaskSystemInfo;

// Per-task data owned by a task system. GUESS: the bits above 22 of the
// word at 0x38 are the id of the owning system.
struct EmTaskData {
    unsigned char unk00[0x38];
    unsigned int flags;  // 0x38
};

// An 8-byte abstract interface; the 0xb8 manager slots are separate storage.
// GUESS: slot names. Size/system-work getters take no task argument.
class XGCORE_API IEmTaskSystem {
public:
    virtual ~IEmTaskSystem();
    virtual void Uninstantiate() = 0;  // [1] GUESS name
    // GUESS: method/argument names; render submission uses an EmTask return buffer.
    virtual EmTask CreateTask(int priority, int context, int flags) = 0;
    virtual void ReleaseTask(EmTask& task) = 0;                                // [3]
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void SetName(EmTask& task, const char* name) = 0;                  // [7]
    virtual void SetProcedure(EmTask& task, IEmTaskFunctor* functor) = 0;      // [8]
    virtual void SetDestructor(EmTask& task, IEmTaskFunctor* functor) = 0;     // [9]
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void* GetWork(EmTask& task) = 0;                                   // [14]
    virtual void* GetSystemWork() = 0;                             // [15]
    virtual int GetWorkSize() = 0;                                 // [16]
    virtual int GetSystemWorkSize() = 0;                           // [17]
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void SetDelay(EmTask& task, short delay, int flag) = 0;            // [20]
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void Flush() = 0;  // [23] GUESS name: waits for the queued tasks
    virtual void vf24() = 0;
    virtual void GetInfo(EmTaskSystemInfo* info) = 0;  // [25] GUESS name

    static IEmTaskSystem* Instantiate(const char* name, int line, const char* file, const void* desc);

    void CancelDelay(EmTask& task, int flag);
};

class XGCORE_API EmTask {
public:
    EmTask();
    EmTask& operator=(EmTaskHandle_t* const handle);
    EmTask& operator=(const EmTask& other);

    void Release();
    void SetName(const char* name);
    void SetProcedure(void (*procedure)(EmTask& task));
    void SetDestructor(void (*destructor)(EmTask& task));
    void* GetWork();
    int GetWorkSize();
    void* GetSystemWork();
    int GetSystemWorkSize();
    void SetDelay(short delay, int flag);
    void CancelDelay(int flag);

private:
    IEmTaskSystem* getTaskSystem();
    void setProcedure(IEmTaskFunctor* functor);
    void setDestructor(IEmTaskFunctor* functor);

public:
    EmTaskData* m_data;  // 0x00
};

}  // namespace Eva
}  // namespace XG
