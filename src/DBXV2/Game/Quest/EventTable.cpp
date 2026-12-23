#include "Game/Quest/EventTable.h"
#include "Game/Quest/QuestScriptSystem.h"
#include "XG/Heap.h"

// Instantiation boundaries observed in the target: the destructor calls the
// separate ~vector<EventTableEntry> (0x1407f6340, itself calling _Tidy at
// 0x1407f6e10) at both destruction sites, and the copy constructor calls the
// vector<int> copy constructor emitted by another TU (0x1402fc450).
extern template std::vector<XG::Game::Quest::EventTableEntry>::~vector();
extern template std::vector<int>::vector(const std::vector<int>&);

namespace XG {
namespace Game {
namespace Quest {

// Memberwise copy: the stateless +0x30 member and the +0x14 padding copy nothing.
EventTable::EventTable(const EventTable& other) = default;

EventTable::EventTable(int id)
    : m_state(id), m_event(-1), m_lastEvent(-1), m_entries(), m_unk30(), m_queue(), m_triggered(0) {}

EventTable::~EventTable() {
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        m_entries[i].Finalize();
    }
    m_entries.clear();
    m_triggered = 0;
    m_unk30.Clear();
    m_queue.clear();
    m_event = -1;
    m_lastEvent = -1;
    std::vector<EventTableEntry>().swap(m_entries);
    std::vector<int>().swap(m_queue);
}

void EventTable::StartNext(QuestScript* script) {
    if (!g_1415681b8 || m_event != kNoEvent || !g_1415681b8->m_flow930->CanStart()) {
        return;
    }
    std::vector<int>::iterator it = m_queue.begin();
    if (it != m_queue.end()) {
        int event = *it;
        if (script && g_1415681b8) {
            if (!g_1415681b8->m_flow930->IsDirect()) {
                NotifyEventStart(script, m_state, event);
                m_event = kWaitEvent;
            } else {
                SetEventImpl(event);
            }
        }
        m_queue.erase(it);
    }
}

void EventTable::Leave() {
    m_unk30.Clear();
    m_queue.clear();
    m_event = kNoEvent;
    m_lastEvent = kNoEvent;
}

void EventTable::Finalize() {
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        m_entries[i].Finalize();
    }
    m_entries.clear();
    m_triggered = 0;
    m_unk30.Clear();
    m_queue.clear();
    m_event = kNoEvent;
    m_lastEvent = kNoEvent;
}

// As in the game: this takes the first event with another number, where
// IsEventRun takes the one with this number.
int EventTable::IsOtherEventRun(int event) {
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_entries[i].m_event != event) {
            return m_entries[i].m_ran;
        }
    }
    return 0;
}

int EventTable::IsEventRun(int event) {
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_entries[i].m_event == event) {
            return m_entries[i].m_ran;
        }
    }
    return 0;
}

int EventTable::IsBusy() {
    return m_event != kNoEvent;
}

void EventTable::AddAction(int state, int event, int type, int param, EventRandom* random, int* counter) {
    if (m_state != state || event < 0) {
        return;
    }
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_entries[i].m_state == state && m_entries[i].m_event == event) {
            m_entries[i].AddAction(type, param, random, counter);
            return;
        }
    }
    EventTableEntry entry(state, event);
    entry.AddAction(type, param, random, counter);
    m_entries.push_back(entry);
}

void EventTable::AddCondition(int state, int event, int type, int param, EventRandom* random, int* counter) {
    if (m_state != state || event < 0) {
        return;
    }
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_entries[i].m_state == state && m_entries[i].m_event == event) {
            m_entries[i].AddCondition(type, param, random, counter);
            return;
        }
    }
    EventTableEntry entry(state, event);
    entry.AddCondition(type, param, random, counter);
    m_entries.push_back(entry);
}

void EventTable::Restart() {
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        m_entries[i].Restart();
    }
    m_triggered = 0;
    m_unk30.Clear();
    m_queue.clear();
    m_event = kNoEvent;
    m_lastEvent = kNoEvent;
}

// The game has this as a call and expanded in EndEvent.
__forceinline void EventTable::StopImpl() {
    if (g_1415681b8 && !g_1415681b8->m_flow930->IsDirect() && m_event != kNoEvent && m_event != kWaitEvent &&
        g_14157f0b0) {
        g_14157f0b0->Reset();
    }
    m_event = kNoEvent;
    m_lastEvent = kNoEvent;
    m_triggered = 0;
}

void EventTable::Stop() {
    StopImpl();
}

void EventTable::EndEvent(QuestScript* script, int event) {
    if (script && g_1415681b8) {
        if (!g_1415681b8->m_flow930->IsDirect()) {
            if (m_event != kNoEvent && m_event != kWaitEvent) {
                NotifyEventEnd(script, m_state, event);
            }
            m_event = kWaitEvent;
        } else {
            StopImpl();
        }
    }
}

int EventTable::RunActions(QuestScript* script, EventVars* vars) {
    unsigned int i = 0;
    if (m_event == kNoEvent) {
        return 0;
    }
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (; i < count; ++i) {
        if (m_entries[i].m_event == m_event) {
            if (m_entries[i].m_done == 0) {
                if (m_entries[i].RunActions(script, vars, &m_unk30)) {
                    EndEvent(script, m_event);
                }
                return 1;
            }
            EndEvent(script, m_event);
        }
    }
    return 0;
}

__forceinline void EventTable::SetEventImpl(int event) {
    m_event = event;
    if (event != kWaitEvent) {
        m_lastEvent = event;
    }
}

void EventTable::SetEvent(int event) {
    SetEventImpl(event);
}

void EventTable::QueueEvent(int event) {
    int value = event;
    m_queue.push_back(value);
}

void EventTable::TestConditions(QuestScript* script, EventVars* vars) {
    if (m_event != kNoEvent || m_triggered) {
        return;
    }
    unsigned int count = static_cast<unsigned int>(m_entries.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_entries[i].m_done == 0 && m_entries[i].m_triggered == 0 &&
            m_entries[i].TestConditions(script, vars, &m_unk30)) {
            m_triggered = 1;
            NotifyEventTrigger(script, m_state, m_entries[i].m_event);
            break;
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
