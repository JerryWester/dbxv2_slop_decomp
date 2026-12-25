#pragma once
// Expanded by the game in FrameworkCore::vf04 (0x1800c0650), for xgcore only.
// The DLL still exports it.
#include "XG/Profiler.h"

namespace XG {
namespace Profiler {

inline void DetachProfiler() {
    if (s_profiler) {
        s_profiler->OnDetach();
        delete s_profiler;
        s_profiler = nullptr;
    }
}

}  // namespace Profiler
}  // namespace XG
