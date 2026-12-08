#include "XG/Timer.h"

#include <windows.h>

namespace XG {

Timer::Timer()
    : m_stopped(1), m_start(0), m_stop(0), m_last_update(0), m_total(0.0f), m_elapsed(0.0f) {}

Timer::~Timer() = default;

void Timer::Reset() {
    m_stopped = 1;
    m_start = 0;
    m_stop = 0;
    m_last_update = 0;
    m_total = 0.0f;
    m_elapsed = 0.0f;
}

void Timer::Start() {
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    if (m_stopped) {
        m_start += count.QuadPart - m_stop;
        m_last_update += count.QuadPart - m_stop;
    }
    m_stop = 0;
    m_stopped = 0;
}

void Timer::Stop() {
    if (!m_stopped) {
        m_stopped = 1;
        LARGE_INTEGER count;
        QueryPerformanceCounter(&count);
        m_stop = count.QuadPart;
        m_elapsed = 0.0f;
    }
}

void Timer::Update() {
    LARGE_INTEGER count;
    QueryPerformanceFrequency(&count);
    const auto frequency = static_cast<std::uint64_t>(count.QuadPart);
    std::uint64_t now;
    if (!m_stopped) {
        QueryPerformanceCounter(&count);
        now = count.QuadPart;
        m_elapsed = static_cast<float>(now - m_last_update) / static_cast<float>(frequency);
        m_last_update = now;
    } else {
        now = m_stop;
    }
    m_total = static_cast<float>(now - m_start) / static_cast<float>(frequency);
}

float Timer::GetElapsedTime() const { return m_elapsed; }
float Timer::GetTotalTime() const { return m_total; }

}  // namespace XG
