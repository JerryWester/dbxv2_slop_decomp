#pragma once
// XG::Timer: frame timer of the application framework (IFramework::DoGetTimer).
#include "XG/Api.h"
#include <cstdint>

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

}  // namespace XG
