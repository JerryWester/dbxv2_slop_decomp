#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {

enum ThreadPriority {
    kThreadPriority_Highest = 0,
    kThreadPriority_AboveNormal = 1,
    kThreadPriority_Normal = 2,
    kThreadPriority_BelowNormal = 3,
    kThreadPriority_Lowest = 4,
    kThreadPriority_Invalid = 0x7fffffff,
};

struct ThreadDesc {
    const char* name;            // +0x00
    unsigned int stack_size;     // +0x08
    unsigned int unk0c;          // +0x0c
    ThreadPriority priority;     // +0x10
    unsigned __int64 affinity;   // +0x18
};

class IThreadFunctor {
public:
    virtual ~IThreadFunctor() {}
    virtual unsigned int operator()() = 0;
};

template <class T>
class ThreadFunctor : public IThreadFunctor {
public:
    typedef unsigned int (T::*EntryFunc)(void*);

    ThreadFunctor(T* obj, EntryFunc func, void* arg) : m_obj(obj), m_func(func), m_arg(arg) {}
    virtual ~ThreadFunctor() {}
    virtual unsigned int operator()() { return (m_obj->*m_func)(m_arg); }

private:
    T* m_obj;          // +0x08
    EntryFunc m_func;  // +0x10
    void* m_arg;       // +0x18
};

XGCORE_API unsigned int __stdcall core_thread_main(void* arg);
XGCORE_API ErrorCode ThreadCreate(const ThreadDesc& desc, unsigned int (__stdcall* entry)(void*), void* arg,
                                  void*& out_handle);
XGCORE_API void ThreadRelease(void* handle);
XGCORE_API int ThreadWait(void* handle);
XGCORE_API void ThreadExit(int code);
XGCORE_API void ThreadGetHandle(void*& out_handle);
XGCORE_API void ThreadGetID(unsigned long& out_id);
// Distinct exported overload used by per-thread file-request routing.
XGCORE_API unsigned long ThreadGetID();
XGCORE_API ThreadPriority ThreadGetPriority(void* handle);
XGCORE_API void ThreadSetPriority(void* handle, ThreadPriority priority);

}  // namespace XG
