#include "Game/Lobby/CProc.h"

#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

CProcBase::CProcBase()
    : m_prevCount(0), m_count(0), m_unk10(0), m_state(0), m_prevStateCount(0), m_stateCount(0), m_stateTime(0.0f), m_delta(0.0f) {}

CProcBase::~CProcBase() {}

void CProcBase::sub_1404115d0() {
    m_prevCount = m_count;
    if (m_count < 0xffffffffu) {
        ++m_count;
    }
    m_prevStateCount = m_stateCount;
    if (m_stateCount < 0xffffffffu) {
        ++m_stateCount;
    }
    m_stateTime += m_delta;
    m_delta = Common::GetFrameDelta();
    vf01();
}

void CProcBase::Reset() {
    m_count = 0;
    m_stateCount = 0;
}

void CProcBase::sub_1404116a0(int state) {
    m_state = state;
    m_stateCount = 0;
    m_stateTime = 0.0f;
    m_delta = 0.0f;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
