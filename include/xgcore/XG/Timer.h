#pragma once
// XG::Timer: frame timer of the application framework (IFramework::DoGetTimer).
#include "XG/Api.h"
#include <cstdint>
#ifdef XGCORE_EXPORTS
#include <windows.h>
#endif

namespace XG {

class XGCORE_API Timer {
public:
    Timer();
    ~Timer();
    void Reset();
    void Start();
    void Stop();
    void Update();
    float GetElapsedTime() const;  // seconds since the last frame
    float GetTotalTime() const;

private:
    int m_stopped;
    std::uint64_t m_start;
    std::uint64_t m_stop;
    std::uint64_t m_last_update;
    float m_total;
    float m_elapsed;
};

#ifdef XGCORE_EXPORTS
// LTCG inlined these inside xgcore.
inline float Timer::GetElapsedTime() const { return m_elapsed; }

inline void Timer::Reset() {
    m_stopped = 1;
    m_start = 0;
    m_stop = 0;
    m_last_update = 0;
    m_total = 0.0f;
    m_elapsed = 0.0f;
}

inline void Timer::Start() {
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    if (m_stopped) {
        m_start += count.QuadPart - m_stop;
        m_last_update += count.QuadPart - m_stop;
    }
    m_stop = 0;
    m_stopped = 0;
}

inline void Timer::Stop() {
    if (!m_stopped) {
        m_stopped = 1;
        LARGE_INTEGER count;
        QueryPerformanceCounter(&count);
        m_stop = count.QuadPart;
        m_elapsed = 0.0f;
    }
}
#endif

}  // namespace XG
