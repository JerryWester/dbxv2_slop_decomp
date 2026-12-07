#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmTask;
class IEmTaskFunctor;

// Per-task data owned by a task system. GUESS: the bits above 22 of the
// word at 0x38 are the id of the owning system.
struct EmTaskData {
    unsigned char unk00[0x38];
    unsigned int flags;  // 0x38
};

// GUESS: slot names from the EmTask wrappers that call them. The size and
// system-work getters take no task (the wrappers pass none).
class XGCORE_API IEmTaskSystem {
public:
    virtual ~IEmTaskSystem();
    virtual void Uninstantiate();  // [1] GUESS name
    virtual void vf02();
    virtual void ReleaseTask(EmTask& task);                                // [3]
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void SetName(EmTask& task, const char* name);                  // [7]
    virtual void SetProcedure(EmTask& task, IEmTaskFunctor* functor);      // [8]
    virtual void SetDestructor(EmTask& task, IEmTaskFunctor* functor);     // [9]
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void* GetWork(EmTask& task);                                   // [14]
    virtual void* GetSystemWork();                             // [15]
    virtual int GetWorkSize();                                 // [16]
    virtual int GetSystemWorkSize();                           // [17]
    virtual void vf18();
    virtual void vf19();
    virtual void SetDelay(EmTask& task, short delay, int flag);            // [20]
    virtual void vf21();
    virtual void vf22();
    virtual void Flush();  // [23] GUESS name: waits for the queued tasks

    static IEmTaskSystem* Instantiate(const char* name, int line, const char* file, const void* desc);

    void CancelDelay(EmTask& task, int flag);

    unsigned char m_unk08[0x78];
    int m_id;          // 0x80
    unsigned char m_unk84[8];
    int m_active;      // 0x8c
    unsigned char m_unk90[0x28];
};

class XGCORE_API EmTask {
public:
    void Release();
    void SetName(const char* name);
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
