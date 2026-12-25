#pragma once
// Functions of XG/Thread.cpp that the game expands in AE::Stream::Finalize
// (0x1800be210), for xgcore only. The DLL still exports them.
#include <windows.h>

#include "XG/Thread.h"

namespace XG {

inline void ThreadRelease(void* handle) {
    if (handle) {
        CloseHandle(handle);
    }
}

inline int ThreadWait(void* handle) {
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

}  // namespace XG
