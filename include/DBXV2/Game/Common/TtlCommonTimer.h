#pragma once

#include "xgcore/XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

class TtlCommonTimer : public Singleton<TtlCommonTimer> {
public:
    TtlCommonTimer();
    void Reset();
    unsigned int GetRemaining() const;
    int IsFinished() const;
    int IsStarted() const;
    void Start();
    void Update();
    float GetElapsed() const;
    void SetPaused(int paused);              // folded: 0x14017ab20
    void SetDuration(unsigned int seconds);  // 0x140684770 (GUESS: name)

    int m_started;            // 0x08
    unsigned int m_duration;  // 0x0c, frames
    int m_running;            // 0x10
    int m_paused;             // 0x14
    float m_elapsed;          // 0x18, frames
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
