#include "Game/System/UserLog/Subscriber.h"
#include "XG/Heap.h"
#include <windows.h>

namespace XG {
namespace Game {
namespace System {
namespace UserLog {

Subscriber::Subscriber() : m_broker(nullptr), m_state(0), m_cursor(0) {
    SetThreadFunc(&Subscriber::threadMain);
    Start(0, kThreadPriority_BelowNormal, 0x4000);
}

inline Subscriber::~Subscriber() {
    if (!IsFinished(0)) {
        RequestStop(0);
        Wait(0);
    }
}

void Subscriber::BeginFlush() {
    m_mutex.Lock();
    if (m_broker && m_state == 0) {
        m_cursor = 0;
        m_state = 1;
    }
    m_mutex.Unlock();
    OnBeginFlush();
}

void Subscriber::AttachBroker(Broker* broker) {
    m_mutex.Lock();
    m_broker = broker;
    m_mutex.Unlock();
}

void Subscriber::EndFlush() {
    m_mutex.Lock();
    if (m_broker && m_state == 1) {
        m_state = 2;
        std::size_t count = m_broker->GetRecordCount();
        for (; m_cursor < count; ++m_cursor) {
            OnLog(m_broker->GetRecord(static_cast<int>(m_cursor)));
        }
        m_state = 0;
    }
    m_mutex.Unlock();
    OnEndFlush();
}

void Subscriber::threadMain() {
    while (!IsStop()) {
        if (m_broker && m_state == 1 && !m_broker->IsEmpty()) {
            m_mutex.Lock();
            std::size_t count = m_broker->GetRecordCount();
            for (; m_cursor < count; ++m_cursor) {
                OnLog(m_broker->GetRecord(static_cast<int>(m_cursor)));
            }
            m_mutex.Unlock();
        }
        Sleep(1);
    }
}

}  // namespace UserLog
}  // namespace System
}  // namespace Game
}  // namespace XG
