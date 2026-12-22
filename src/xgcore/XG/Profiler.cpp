#include "XG/Profiler.h"

namespace XG {
namespace Profiler {

IProfiler* s_profiler;  // dat_1805d2d68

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

IProfiler* GetProfiler() {
    return s_profiler;
}

}  // namespace Profiler
}  // namespace XG
