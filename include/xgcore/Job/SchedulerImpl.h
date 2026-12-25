#pragma once
// Expanded by the game in FrameworkCore::vf04 (0x1800c0650) and vf06
// (0x1800c0b30), for xgcore only. The class still exports them.
#include "Job/Scheduler.h"

namespace XG {
namespace Job {

inline void Scheduler::Stop() { releaseWorker(); }

inline void Scheduler::Update() {
    CleanupSection();
    if (m_desc_dirty) {
        m_desc_dirty = 0;
        releaseWorker();
        createWorker(m_pending_desc);
    }
}

}  // namespace Job
}  // namespace XG
