#pragma once
#include "XG/Monitor.h"
#include <list>

namespace XG {
namespace Game {
namespace Quest {

class QuestAutoTalk;
class QuestBattleTalk;
class QuestCommonTalk;
class QuestDialogueTalk;

// One line that waits to be shown. GUESS: names from the way the manager uses
// the members.
struct TalkRequest {
    int table;     // 0x00 message table: 0xc quest talk, 0xf dialogue, 0x1a.. remarks
    int line;      // 0x04 talk of the quest or line of the message table
    int priority;  // 0x08
    int speaker;   // 0x0c character id
    int state;     // 0x10 state that QuestBattleTalk takes on
    int wait;      // 0x14 0: takes the place of the line on the screen
    int costume;   // 0x18
    int face;      // 0x1c
    int cast;      // 0x20
    int value;     // 0x24
    float age;     // 0x28 seconds in the queue
    int remark;    // 0x2c set for every line that is not a talk of the quest
    int dialogue;  // 0x30
    int reserve;   // 0x34 id under which StartNext finds the line

    TalkRequest() {}
    void Reset() {
        table = -1;
        line = -1;
        priority = -1;
        speaker = 0;
        state = 0;
        wait = 1;
        costume = 0;
        face = -1;
        age = 0.0f;
        remark = 1;
        dialogue = 0;
        reserve = -1;
        cast = -1;
        value = 0;
    }
    TalkRequest& operator=(const TalkRequest& other) {
        table = other.table;
        line = other.line;
        priority = other.priority;
        speaker = other.speaker;
        state = other.state;
        wait = other.wait;
        costume = other.costume;
        face = other.face;
        age = other.age;
        remark = other.remark;
        dialogue = other.dialogue;
        reserve = other.reserve;
        cast = other.cast;
        value = other.value;
        return *this;
    }
};

// Queues the lines that a mission wants to show and hands them one by one to
// QuestBattleTalk. Quest global +0x940. GUESS: all names but the class.
class QuestTalkManager {
public:
    QuestTalkManager();
    virtual ~QuestTalkManager();

    void StopAll();                     // 0x140803b20
    void ClearAutoTalk();               // 0x140803b60
    void ClearRequests();               // 0x140803b70
    int IsFree();                       // 0x140803c30
    int IsTalkFinished(int talk);       // 0x140803ca0
    int IsChoiceMade(int talk);         // 0x140803db0
    int IsStockLineFinished(int line);  // 0x140803e40
    void StartGreeting(int cast);       // 0x140803ec0
    void StartNpcTalk(int talk, int cast, int value);  // 0x140803f70
    void Request(int table, int line, int priority, int speaker, int state, int reserve, int wait,
                 int costume, int face, int cast, int value);  // 0x140804040
    void StartStockLine(int line);      // 0x1408043d0
    void LoadAutoTalk();                // 0x140804480
    void StartNext(int reserve);        // 0x140804490
    void Update();                      // 0x140804640
    QuestBattleTalk* GetBattleTalk();   // 0x140804860

private:
    std::list<TalkRequest> m_requests;  // 0x08
    QuestBattleTalk* m_battleTalk;      // 0x18 made at the first use
    QuestCommonTalk* m_commonTalk;      // 0x20
    QuestDialogueTalk* m_dialogueTalk;  // 0x28
    QuestAutoTalk* m_autoTalk;          // 0x30
    float m_freeTime;                   // 0x38 seconds since the last line
    float m_maxAge;                     // 0x3c
    float m_remarkGap;                  // 0x40
    TalkRequest m_current;              // 0x44
    int m_autoTalkStarted;              // 0x7c
    Monitor m_monitor;                  // 0x80
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
