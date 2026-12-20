#include "XG/Thread.h"
#include <process.h>
#include <windows.h>

namespace XG {

static const int kWinThreadPriorityTable[5] = {
    THREAD_PRIORITY_HIGHEST,
    THREAD_PRIORITY_ABOVE_NORMAL,
    THREAD_PRIORITY_NORMAL,
    THREAD_PRIORITY_BELOW_NORMAL,
    THREAD_PRIORITY_LOWEST,
};

#pragma pack(push, 8)
struct ThreadNameInfo {
    DWORD dwType;
    LPCSTR szName;
    DWORD dwThreadID;
    DWORD dwFlags;
};
#pragma pack(pop)

unsigned int __stdcall core_thread_main(void* arg) {
    IThreadFunctor* functor = static_cast<IThreadFunctor*>(arg);
    unsigned int ret = (*functor)();
    if (functor) {
        delete functor;
    }
    _endthreadex(ret);
    return ret;
}

ErrorCode ThreadCreate(const ThreadDesc& desc, unsigned int (__stdcall* entry)(void*), void* arg, void*& out_handle) {
    if (desc.priority < kThreadPriority_Highest) {
        return kErrorCode_InvalidArg;
    }
    if (desc.priority > kThreadPriority_Lowest) {
        return kErrorCode_InvalidArg;
    }

    unsigned int thread_id = 0;
    out_handle = reinterpret_cast<void*>(_beginthreadex(nullptr, desc.stack_size, entry, arg, CREATE_SUSPENDED, &thread_id));
    if (!out_handle) {
        return kErrorCode_Error;
    }

    ThreadNameInfo info;
    info.dwType = 0x1000;
    info.szName = desc.name;
    info.dwThreadID = thread_id;
    info.dwFlags = 0;
    __try {
        RaiseException(0x406D1388, 0, sizeof(info) / sizeof(ULONG_PTR), reinterpret_cast<ULONG_PTR*>(&info));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }

    ThreadSetPriority(out_handle, desc.priority);
    ResumeThread(out_handle);
    return kErrorCode_Success;
}

void ThreadRelease(void* handle) {
    if (handle) {
        CloseHandle(handle);
    }
}

int ThreadWait(void* handle) {
    if (!handle) {
        return 0;
    }
    WaitForSingleObject(handle, INFINITE);
    DWORD exit_code = 0;
    if (!GetExitCodeThread(handle, &exit_code)) {
        return 0;
    }
    return static_cast<int>(exit_code);
}

void ThreadExit(int code) {
    _endthreadex(static_cast<unsigned int>(code));
}

void ThreadGetHandle(void*& out_handle) {
    out_handle = GetCurrentThread();
}

void ThreadGetID(unsigned long& out_id) {
    out_id = GetCurrentThreadId();
}

unsigned long ThreadGetID() {
    return GetCurrentThreadId();
}

ThreadPriority ThreadGetPriority(void* handle) {
    int win_prio = GetThreadPriority(handle);
    for (unsigned int i = 0; i < 5; ++i) {
        if (win_prio == kWinThreadPriorityTable[i]) {
            return static_cast<ThreadPriority>(i);
        }
    }
    return kThreadPriority_Invalid;
}

void ThreadSetPriority(void* handle, ThreadPriority priority) {
    if (static_cast<unsigned int>(priority) <= kThreadPriority_Lowest) {
        SetThreadPriority(handle, kWinThreadPriorityTable[priority]);
    }
}

}  // namespace XG
