#include "XG/ProfilerImpl.h"

namespace XG {
namespace Profiler {

IProfiler* s_profiler;  // dat_1805d2d68

void AttachProfiler(IProfiler* profiler) {
    s_profiler = profiler;
    if (profiler) {
        profiler->OnAttach();
    }
}

IProfiler* GetProfiler() {
    return s_profiler;
}

}  // namespace Profiler
}  // namespace XG
