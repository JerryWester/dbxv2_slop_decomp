#pragma once
#include <string>
#include <vector>

#include "Eva/EmRandom.h"
#include "Game/Quest/EventTable.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {
class OggyBase;
class QTheme;
}  // namespace Menu
namespace Quest {

// The script file of a quest (data/quest/<type>/<id>.qed). GUESS: names.
struct QedFile {
    struct Command {
        short m_type;
        short m_event;
        short m_state;
        short m_pad06;
        int m_param;
    };
    struct Script {
        int m_unk00;
        int m_conditionCount;
        unsigned int m_conditions;  // from the file start
        int m_actionCount;
        unsigned int m_actions;  // from the file start
    };

    Script* GetScript() {
        return m_count08 > 0 ? reinterpret_cast<Script*>(reinterpret_cast<char*>(this) + m_offset0c) : nullptr;
    }
    char m_magic00[8];
    int m_count08;
    unsigned int m_offset0c;
};

struct EventRandom {
    EventRandom() : m_random(0), m_current(&m_random) {}

    Eva::EmRandom m_random;
    Eva::EmRandom* m_current;
};

// Texts and a number the whole script shares. GUESS: names.
struct EventVars {
    EventVars() { Clear(); }
    void Clear();                         // 0x1407e9560
    void SetRandom(EventRandom* random);  // 0x14001f580 (empty, identical-code-folded)

    std::string m_text;
    std::string m_texts[10];
    int m_unk160;
};

// RTTI EventRuntimeData (vtable dat_141110d20): the running script of a
// quest, made from its .qed file.
class EventRuntimeData {
public:
    enum { kPauseConditions = 1 };

    EventRuntimeData();           // 0x1407f61b0
    virtual ~EventRuntimeData() {  // deleting 0x1407f6420
        unsigned int count = static_cast<unsigned int>(m_tables.size());
        for (unsigned int i = 0; i < count; ++i) {
            m_tables[i].Finalize();
        }
        m_tables.clear();
        m_vars.Clear();
        std::vector<EventTable>().swap(m_tables);
    }

    // Goes to another state. With `restart` every event may run again.
    void ChangeState(int state, int restart, int value);  // 0x1407f65c0
    void ChangeStateImpl(int state, int restart, int value);
    void AddFlags(int flags);                             // 0x1407f6710
    void SetEvent(int state, int event);                  // 0x1407f6720
    int IsEventRun(int state, int event);                 // 0x1407f6780
    int IsOtherEventRun(int state, int event);            // 0x1407f67f0
    void QueueEvent(int state, int event);                // 0x1407f6860
    void StopEvent(int state, int event);                 // 0x1407f68c0
    void Update(QuestScript* script);                     // 0x1407f6930
    void Load(QedFile* file);                             // 0x1407f6a00
    void AddCondition(int state, int event, int type, int param, EventRandom* random, int* counter);
    void AddAction(int state, int event, int type, int param, EventRandom* random, int* counter);

    int m_state;                       // +0x008
    std::vector<EventTable> m_tables;  // +0x010
    EventVars m_vars;                  // +0x028
    int m_flags;                       // +0x190
};
static_assert(sizeof(EventRuntimeData) == 0x198, "observed allocation");

// One script of the running quest. GUESS: names.
struct CommandPlayer;
struct QuestScript {
    void Start();               // 0x1407efad0
    void Update(float frames);  // 0x1407efcf0

    int m_state00;    // +0x00: where the script is to be
    int m_restart04;  // +0x04
    int m_value08;    // +0x08
    int m_pad0c;
    QedFile* m_file10;
    CommandPlayer* m_object18;  // what action 93 plays and 102 waits for
    Menu::QTheme* m_theme20;    // what action 30 shows
    Menu::OggyBase* m_menu28;  // the dialog that an action opened
    unsigned char m_unknown30[0x48 - 0x30];
    EventRuntimeData* m_runtime48;
    int m_dialog50;  // a dialog is to be opened, with the number below
    int m_dialog54;
};
static_assert(sizeof(QuestScript) == 0x58, "stride of the scripts");

// GUESS: name. The object that holds the scripts of the quest.
struct QuestScriptSet {
    void Start();               // 0x1407fd9f0
    void Update(float frames);  // 0x1407fd3b0

    unsigned char m_unknown00[0x20];
    QuestScript m_scripts20[1];  // the quest system has the count
};

// The two handlers, one switch over the number each. Nonzero: the condition
// holds, or the action has ended.
int TestQuestCondition(QuestScript* script, EventContext* context);  // 0x1407edca0
int RunQuestAction(QuestScript* script, EventContext* context);      // 0x1407e9af0

}  // namespace Quest
}  // namespace Game
}  // namespace XG
