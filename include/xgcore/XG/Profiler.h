#pragma once
#include "XG/Api.h"

namespace XG {
namespace Profiler {

// An installable profiler backend. xgcore only forwards to it. DBXV2.exe and
// render_pass_x64.dll do not import these functions.
// GUESS: slot names, from the exported functions that call them.
class IProfiler {
public:
    virtual ~IProfiler() {}
    virtual void OnAttach() = 0;  // [1]
    virtual void OnDetach() = 0;  // [2]
    virtual void OnSync() = 0;    // [3]
};

XGCORE_API void AttachProfiler(IProfiler* profiler);
// Notifies the installed profiler, then deletes it.
XGCORE_API void DetachProfiler();
XGCORE_API void Sync();
XGCORE_API IProfiler* GetProfiler();

}  // namespace Profiler
}  // namespace XG
