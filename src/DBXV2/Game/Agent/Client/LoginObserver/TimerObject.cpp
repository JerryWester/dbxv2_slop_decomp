#include "Game/Agent/Client/LoginObserver/TimerObject.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Agent { namespace Client { namespace LoginObserver {
TimerObject g_timer_object;

inline TimerObject::~TimerObject() {}
TimerObject* TimerObject::Update(int elapsed) {
    if (m_active != 0) {
        m_remaining -= elapsed;
        if (m_remaining <= 0) return nullptr;
    }
    return this;
}
}}}}}
