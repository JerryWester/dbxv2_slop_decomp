#include "Game/Quest/EventRuntimeData.h"
#include "XG/Heap.h"

// Members that the game calls at their shared out-of-line copies.
namespace std {
extern template vector<XG::Game::Quest::EventCommand>::~vector();  // 0x1407b3fd0
}

namespace XG {
namespace Game {
namespace Quest {

EventTableEntry::EventTableEntry(int state, int event)
    : m_state(state), m_event(event), m_triggered(0), m_done(0), m_ran(0) {}

// The game has this as a call and expanded in the destructor.
__forceinline void EventTableEntry::FinalizeImpl() {
    m_state = -1;
    m_event = -1;
    m_conditions.clear();
    m_actions.clear();
    m_work.Clear();
    m_triggered = 0;
    m_done = 0;
    m_ran = 0;
}

static __declspec(noinline) void FreeCommands(std::vector<EventCommand>& commands) {  // 0x1407f6f40
    std::vector<EventCommand>().swap(commands);
}

EventTableEntry::~EventTableEntry() {
    FinalizeImpl();
    FreeCommands(m_conditions);
    FreeCommands(m_actions);
}

void EventTableEntry::Finalize() {
    FinalizeImpl();
}

int EventTableEntry::RunActions(QuestScript* script, EventVars* vars, EventTableSub30* table) {
    unsigned int count = static_cast<unsigned int>(m_actions.size());
    for (unsigned int i = 0; i < count; ++i) {
        EventCommand& command = m_actions[i];
        if (command.m_done == 0) {
            m_context.m_type = command.m_type;
            m_context.m_param = command.m_param;
            m_context.m_state = m_state;
            m_context.m_event = m_event;
            m_context.m_index = command.m_index;
            m_context.m_eventWork = &m_work;
            m_context.m_work = &command.m_work;
            m_context.m_vars = vars;
            m_context.m_table = table;
            if (!RunQuestAction(script, &m_context)) {
                m_done = 1;
                m_ran = 1;
                return 0;
            }
            m_actions[i].m_done = 1;
            m_actions[i].m_ran = 1;
            m_actions[i].m_work.Clear();
            if (i != count - 1) {
                m_done = 1;
                m_ran = 1;
                return 0;
            }
        }
    }
    m_work.Clear();
    m_done = 1;
    m_ran = 1;
    return 1;
}

void EventTableEntry::AddAction(int type, int param, EventRandom* random, int* counter) {
    EventCommand command;
    command.m_type = type;
    command.m_param = param;
    command.m_index = (*counter)++;
    command.m_done = 0;
    command.m_work.SetRandom(random);
    m_actions.push_back(command);
}

void EventTableEntry::AddCondition(int type, int param, EventRandom* random, int* counter) {
    EventCommand command;
    command.m_type = type;
    command.m_param = param;
    command.m_index = (*counter)++;
    command.m_done = 0;
    command.m_work.SetRandom(random);
    m_conditions.push_back(command);
}

void EventTableEntry::Restart() {
    unsigned int conditionCount = static_cast<unsigned int>(m_conditions.size());
    for (unsigned int i = 0; i < conditionCount; ++i) {
        m_conditions[i].m_done = 0;
        m_conditions[i].m_work.Clear();
    }
    unsigned int actionCount = static_cast<unsigned int>(m_actions.size());
    for (unsigned int i = 0; i < actionCount; ++i) {
        m_actions[i].m_done = 0;
        m_actions[i].m_work.Clear();
    }
    m_work.Clear();
    m_triggered = 0;
    m_done = 0;
}

// All conditions are asked every time, also when one of them has already
// failed.
int EventTableEntry::TestConditions(QuestScript* script, EventVars* vars, EventTableSub30* table) {
    int result = 1;
    unsigned int count = static_cast<unsigned int>(m_conditions.size());
    for (unsigned int i = 0; i < count; ++i) {
        EventCommand& command = m_conditions[i];
        if (command.m_done == 0) {
            m_context.m_type = command.m_type;
            m_context.m_param = command.m_param;
            m_context.m_state = m_state;
            m_context.m_event = m_event;
            m_context.m_index = command.m_index;
            m_context.m_eventWork = &m_work;
            m_context.m_work = &command.m_work;
            m_context.m_vars = vars;
            m_context.m_table = table;
            if (TestQuestCondition(script, &m_context)) {
                m_conditions[i].m_work.Clear();
                m_conditions[i].m_ran = 1;
            } else {
                result = 0;
            }
        }
    }
    if (result) {
        m_triggered = 1;
    }
    return result;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
