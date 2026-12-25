#include "Game/Quest/EventRuntimeData.h"
#include "Game/Quest/QuestScriptSystem.h"
#include "XG/Heap.h"

// Members that the game calls at their shared out-of-line copies.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);  // 0x140041b20
extern template basic_string<char>::~basic_string();                                 // 0x140020520
}

namespace XG {
namespace Game {
namespace Quest {

EventRuntimeData::EventRuntimeData() : m_state(0), m_flags(0) {}

// The game has this as a call and expanded in Load.
__forceinline void EventRuntimeData::ChangeStateImpl(int state, int restart, int value) {
    if (m_state != state) {
        unsigned int count = static_cast<unsigned int>(m_tables.size());
        for (unsigned int i = 0; i < count; ++i) {
            const int tableState = m_tables[i].m_state;
            if (tableState == m_state && !m_tables[i].IsBusy()) {
                if (restart) {
                    unsigned int tableCount = static_cast<unsigned int>(m_tables.size());
                    for (unsigned int j = 0; j < tableCount; ++j) {
                        m_tables[j].Restart();
                    }
                    m_vars.Clear();
                    if (g_1415681b8) {
                        g_1415681b8->m_flow930->OnRestart(value);
                    }
                } else {
                    m_tables[i].Leave();
                }
                break;
            }
        }
        m_state = state;
    }
}

void EventRuntimeData::ChangeState(int state, int restart, int value) {
    ChangeStateImpl(state, restart, value);
}

void EventRuntimeData::AddFlags(int flags) {
    m_flags |= flags;
}

void EventRuntimeData::SetEvent(int state, int event) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state) {
            m_tables[i].SetEvent(event);
            return;
        }
    }
}

int EventRuntimeData::IsEventRun(int state, int event) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state) {
            return m_tables[i].IsEventRun(event);
        }
    }
    return 0;
}

int EventRuntimeData::IsOtherEventRun(int state, int event) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state) {
            return m_tables[i].IsOtherEventRun(event);
        }
    }
    return 0;
}

void EventRuntimeData::QueueEvent(int state, int event) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state) {
            m_tables[i].QueueEvent(event);
            return;
        }
    }
}

void EventRuntimeData::StopEvent(int state, int event) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state && m_tables[i].m_lastEvent == event) {
            m_tables[i].Stop();
            return;
        }
    }
}

// A running event comes first. When none runs, the next one of the queue
// starts, and only then the conditions are tested.
void EventRuntimeData::Update(QuestScript* script) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == m_state) {
            if (!m_tables[i].RunActions(script, &m_vars)) {
                m_tables[i].StartNext(script);
                if (!(m_flags & kPauseConditions)) {
                    m_tables[i].TestConditions(script, &m_vars);
                }
            }
            return;
        }
    }
}

inline void EventRuntimeData::AddCondition(int state, int event, int type, int param, EventRandom* random,
                                          int* counter) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state) {
            m_tables[i].AddCondition(state, event, type, param, random, counter);
            return;
        }
    }
    EventTable table(state);
    table.AddCondition(state, event, type, param, random, counter);
    m_tables.push_back(table);
}

inline void EventRuntimeData::AddAction(int state, int event, int type, int param, EventRandom* random,
                                          int* counter) {
    unsigned int count = static_cast<unsigned int>(m_tables.size());
    for (unsigned int i = 0; i < count; ++i) {
        if (m_tables[i].m_state == state) {
            m_tables[i].AddAction(state, event, type, param, random, counter);
            return;
        }
    }
    EventTable table(state);
    table.AddAction(state, event, type, param, random, counter);
    m_tables.push_back(table);
}

void EventRuntimeData::Load(QedFile* file) {
    if (!file) {
        return;
    }
    EventRandom random;
    if (g_1415681b8) {
        Eva::EmRandom& first = random.m_random;
        first.SetSeed(g_1415681b8->GetSeed(0));
        for (int i = 0; i < 10; ++i) {
            random.m_current->GetInt();
        }
    }
    m_vars.SetRandom(&random);
    int counter = 0;
    QedFile::Script* script = file->GetScript();
    if (script) {
        char* base = reinterpret_cast<char*>(file);
        for (int i = 0; i < script->m_conditionCount; ++i) {
            const QedFile::Script* offsets =
                file->m_count08 <= 0 ? nullptr : reinterpret_cast<QedFile::Script*>(base + file->m_offset0c);
            const QedFile::Command* commands = reinterpret_cast<QedFile::Command*>(base + offsets->m_conditions);
            AddCondition(commands[i].m_state, commands[i].m_event, commands[i].m_type, commands[i].m_param, &random, &counter);
        }
        for (int i = 0; i < script->m_actionCount; ++i) {
            const QedFile::Script* offsets =
                file->m_count08 <= 0 ? nullptr : reinterpret_cast<QedFile::Script*>(base + file->m_offset0c);
            const QedFile::Command* commands = reinterpret_cast<QedFile::Command*>(base + offsets->m_actions);
            AddAction(commands[i].m_state, commands[i].m_event, commands[i].m_type, commands[i].m_param, &random, &counter);
        }
    }
    ChangeStateImpl(0, 0, 0);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
