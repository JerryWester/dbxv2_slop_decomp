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
#ifdef XGCORE_EXPORTS
// LTCG inlined Sync into the frame function of the application framework.
extern IProfiler* s_profiler;  // dat_1805d2d68
XGCORE_API inline void Sync() {
    if (s_profiler) {
        s_profiler->OnSync();
    }
}
#else
XGCORE_API void Sync();
#endif
XGCORE_API IProfiler* GetProfiler();

}  // namespace Profiler
}  // namespace XG
