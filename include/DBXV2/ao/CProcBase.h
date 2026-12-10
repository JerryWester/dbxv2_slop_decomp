#pragma once
#include "XG/Timer.h"

namespace XG {
namespace ao {

class CProcBase {
public:
    CProcBase();
    virtual ~CProcBase();

    virtual void Proc(int arg) = 0;

    void Exec(int arg);
    int GetState() const;
    unsigned int GetTime() const;
    void ResetCount();
    void ResetTime();
    void SetState(int state);

protected:
    unsigned int m_prev_count;  // +0x08
    unsigned int m_count;       // +0x0c
    int m_state;                // +0x10
    Timer m_timer;              // +0x18 (size 0x28)
    int m_reset_timer;          // +0x40
    unsigned int m_elapsed_ms;  // +0x44
};

}  // namespace ao
}  // namespace XG
