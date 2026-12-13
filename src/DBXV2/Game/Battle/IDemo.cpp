#include "XG/Heap.h"
#include "Game/Battle/IDemo.h"

namespace XG { namespace Game { namespace Battle {

IDemo::IDemo()
    : m_steps08(nullptr), m_count10(0), m_step14(-1), m_next18(-1), m_flags1c(0), m_time20(0.0f),
      m_carry24(0.0f) {}

// Expanded in the deleting destructor of this file only (derived classes call it).
inline IDemo::~IDemo() {}

void IDemo::SetNext(int step) {
    if (m_step14 != step) {
        m_next18 = step;
    }
}

float IDemo::GetTime() {
    return m_time20;
}

int IDemo::IsEnd() {
    return m_end;
}

void IDemo::Update(float time) {
    m_time20 += time;
    Execute(m_step14, time);
    if (m_next18 == -1 && m_steps08 && m_step14 >= 0) {
        const Step& step = m_steps08[m_step14];
        if (step.m_time >= 0.0f && m_time20 >= step.m_time) {
            float carry = m_time20 - step.m_time;
            m_next18 = step.m_next;
            m_carry24 = carry;
        }
    }
    if (m_next18 == -1) {
        return;
    }
    Leave(m_step14);
    m_time20 = m_carry24;
    m_step14 = m_next18;
    m_next18 = -1;
    m_carry24 = 0.0f;
    Enter(m_step14);
}

}}}  // namespace XG::Game::Battle
