#include "XG/Profiler.h"

namespace XG {
namespace Profiler {

static IProfiler* s_profiler;  // dat_1805d2d68

void AttachProfiler(IProfiler* profiler) {
    s_profiler = profiler;
    if (profiler) {
        profiler->OnAttach();
    }
}

void DetachProfiler() {
    if (s_profiler) {
        s_profiler->OnDetach();
        delete s_profiler;
        s_profiler = nullptr;
    }
}

void Sync() {
    if (s_profiler) {
        s_profiler->OnSync();
    }
}

IProfiler* GetProfiler() {
    return s_profiler;
}

}  // namespace Profiler
}  // namespace XG
