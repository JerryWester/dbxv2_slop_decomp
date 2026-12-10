#include "ao/CProcBase.h"
#include "XG/Heap.h"

namespace XG {
namespace ao {

CProcBase::CProcBase() {
    m_reset_timer = 1;
    m_elapsed_ms = 0;
    m_prev_count = 0;
    m_count = 0;
    m_state = 0;
}

inline CProcBase::~CProcBase() {}

void CProcBase::Exec(int arg) {
    m_prev_count = m_count;
    if (m_count < 0xffffffffu) {
        ++m_count;
    }
    if (m_reset_timer) {
        m_timer.Reset();
        m_timer.Start();
        m_reset_timer = 0;
    } else {
        m_timer.Update();
    }
    m_elapsed_ms = static_cast<unsigned int>(m_timer.GetTotalTime() * 1000.0f);
    Proc(arg);
}

int CProcBase::GetState() const {
    return m_state;
}

unsigned int CProcBase::GetTime() const {
    return m_elapsed_ms;
}

void CProcBase::ResetCount() {
    m_count = 0;
}

void CProcBase::ResetTime() {
    m_reset_timer = 1;
}

void CProcBase::SetState(int state) {
    m_state = state;
}

}  // namespace ao
}  // namespace XG
