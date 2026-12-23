#pragma once

namespace XG {
namespace Game {
namespace Quest {

struct QuestScript;

// The flow of the quest: which script event starts or ends goes through it,
// so that all players of a room run the same events. GUESS: names.
struct QuestFlow {
    int CanStart();            // 0x1408064f0
    int IsDirect();            // 0x140806580: nonzero when nobody else has to be asked
    void OnRestart(int value);  // 0x140806db0
};

// The part of the quest system (dat_1415681b8) that the scripts use.
struct QuestScriptSystem {
    int GetSeed(int index);  // 0x14080e7b0

    unsigned char m_unknown000[0xbc];
    int m_scriptCountbc;
    unsigned char m_unknown0c0[0x930 - 0xc0];
    QuestFlow* m_flow930;
};
extern QuestScriptSystem* g_1415681b8;

struct QuestEventSync {
    void Reset();  // 0x1401fdb70
};
extern QuestEventSync* g_14157f0b0;

// Each of the three writes into the flow.
void NotifyEventStart(QuestScript* script, int state, int event);    // 0x1407efb50
void NotifyEventEnd(QuestScript* script, int state, int event);      // 0x1407efbb0
void NotifyEventTrigger(QuestScript* script, int state, int event);  // 0x1407efc10

}  // namespace Quest
}  // namespace Game
}  // namespace XG
