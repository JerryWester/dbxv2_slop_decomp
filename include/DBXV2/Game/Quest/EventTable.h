#pragma once
#include <vector>

namespace XG {
namespace Game {
namespace Quest {

struct EventRandom;
struct EventVars;
struct QuestScript;

// One frame of the quest script, see EventRuntimeData.h for the whole.
//
// A script has states. Each state has events, and each event a list of
// conditions and a list of actions. While no event runs, the events of the
// current state are tested in order; the first one whose conditions all hold
// is asked for. It then runs its actions one after the other, at most one
// ending per frame.
// GUESS: all names; only the class name EventTable is in the game.

// What a condition or an action keeps between two frames, and the numbers it
// may use for a random choice, drawn when the script is loaded.
struct EventCommandWork {
    EventCommandWork() { Clear(); }
    void Clear();                         // 0x1407e95c0
    void SetRandom(EventRandom* random);  // 0x1407e9510

    // GUESS: the last value is the step of an action that takes several frames;
    // the first one is often a time.
    int GetState() const;      // 0x140043140, folded with other getters
    void SetState(int state);  // 0x14007d760, folded with other setters

    float GetTime() const { return reinterpret_cast<const float&>(m_values[0]); }
    void SetTime(float time) { reinterpret_cast<float&>(m_values[0]) = time; }

    int m_values[3];
    int m_random[5];
};

// A condition or an action.
struct EventCommand {
    EventCommand() : m_type(-1), m_param(0), m_index(-1), m_done(0), m_ran(0) { m_work.Clear(); }

    int m_type;               // +0x00: number of the condition or action
    int m_param;              // +0x04: where its arguments are in the file
    int m_index;              // +0x08: running number in the script
    EventCommandWork m_work;  // +0x0c
    int m_done;               // +0x2c: not called again
    int m_ran;                // +0x30
};
static_assert(sizeof(EventCommand) == 0x34, "stride of the command lists");

// What the actions of one event share.
struct EventWork {
    EventWork() { Clear(); }
    void Clear();  // 0x1407e95d0

    int m_unk00;
    int m_values04[7];
    int m_unk20;
};

// Stateless member at +0x30: its out-of-line default constructor and Clear()
// are both the shared empty function 0x14001f580, and the copy constructor
// copies nothing between +0x30 and +0x38.
struct EventTableSub30 {
    EventTableSub30();  // 0x14001f580 (empty, identical-code-folded)
    void Clear();       // 0x14001f580 (empty, identical-code-folded)
};

// Handed to the condition and action handlers.
struct EventContext {
    EventContext()
        : m_type(-1), m_param(0), m_state(-1), m_event(-1), m_index(0), m_vars(nullptr),
          m_table(nullptr), m_eventWork(nullptr), m_work(nullptr) {}

    int m_type;                 // +0x00
    int m_param;                // +0x04
    int m_state;                // +0x08
    int m_event;                // +0x0c
    int m_index;                // +0x10
    EventVars* m_vars;          // +0x18
    EventTableSub30* m_table;   // +0x20
    EventWork* m_eventWork;     // +0x28
    EventCommandWork* m_work;   // +0x30
};

// An event: when all conditions hold, the actions run.
struct EventTableEntry {
    EventTableEntry(int state, int event);  // 0x1407f6fd0
    ~EventTableEntry();                     // 0x1407f7050
    void Finalize();                        // 0x1407f70d0
    void FinalizeImpl();
    // Nonzero once the last action has ended.
    int RunActions(QuestScript* script, EventVars* vars, EventTableSub30* table);      // 0x1407f7110
    void AddAction(int type, int param, EventRandom* random, int* counter);            // 0x1407f7250
    void AddCondition(int type, int param, EventRandom* random, int* counter);         // 0x1407f7330
    void Restart();                                                                    // 0x1407f7410
    int TestConditions(QuestScript* script, EventVars* vars, EventTableSub30* table);  // 0x1407f7510

    int m_state;                             // +0x00
    int m_event;                             // +0x04
    int m_triggered;                         // +0x08: the conditions held
    int m_done;                              // +0x0c: the actions have started
    int m_ran;                               // +0x10: the same, kept by a restart
    std::vector<EventCommand> m_conditions;  // +0x18
    std::vector<EventCommand> m_actions;     // +0x30
    EventContext m_context;                  // +0x48
    EventWork m_work;                        // +0x80
};
static_assert(sizeof(EventTableEntry) == 0xa8, "stride of the events");

// The events of one state of the script.
class EventTable {
public:
    enum {
        kNoEvent = -1,
        kWaitEvent = -999,  // the start or the end of an event was reported, the answer is not there yet
    };

    explicit EventTable(int id);
    EventTable(const EventTable& other);
    virtual ~EventTable();

    void Finalize();                                                               // 0x1407f7c60
    void StartNext(QuestScript* script);                                           // 0x1407f7b60
    void Leave();                                                                  // 0x1407f7c30
    int IsOtherEventRun(int event);                                                // 0x1407f7d20
    int IsEventRun(int event);                                                     // 0x1407f7da0
    int IsBusy();                                                                  // 0x1407f7e20
    void AddAction(int state, int event, int type, int param, EventRandom* random,
                   int* counter);                                                  // 0x1407f7e30
    void AddCondition(int state, int event, int type, int param, EventRandom* random,
                      int* counter);                                               // 0x1407f7f80
    void Restart();                                                                // 0x1407f80d0
    void Stop();                                                                   // 0x1407f8160
    void StopImpl();
    void EndEvent(QuestScript* script, int event);                                 // 0x1407f81c0
    int RunActions(QuestScript* script, EventVars* vars);                          // 0x1407f8290
    void SetEvent(int event);                                                      // 0x1407f8370
    void SetEventImpl(int event);
    void QueueEvent(int event);                                                    // 0x1407f8380
    void TestConditions(QuestScript* script, EventVars* vars);                     // 0x1407f83c0

    int m_state;                             // +0x08
    int m_event;                             // +0x0c: the running event
    int m_lastEvent;                         // +0x10
    // +0x14: padding (never initialized or copied)
    std::vector<EventTableEntry> m_entries;  // +0x18..+0x2f
    EventTableSub30 m_unk30;                 // +0x30..+0x37
    std::vector<int> m_queue;                // +0x38..+0x4f: events to start
    int m_triggered;                         // +0x50: an event was asked for and has not ended
};
static_assert(sizeof(EventTable) == 0x58, "stride of the states");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
