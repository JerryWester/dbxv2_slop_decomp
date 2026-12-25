#pragma once
#include "XG/Monitor.h"
#include <vector>

namespace XG {
namespace Game {
namespace Quest {
namespace Cast { class EventCast; }

// Shows lines of the quest's conversation file by itself when a condition on
// characters or on the battle comes true. GUESS: all names but the class.
class QuestAutoTalk {
public:
    enum Action {
        kActionInfomationAlone,  // shows the talk as a message of the quest, without the speaker
        kActionInfomation,       // the same with the speaker
        kActionTalk,             // asks QuestTalkManager for the line
    };
    enum Group {
        kGroupOne,     // the member with the number in the condition
        kGroupPlayer,
        kGroup2,       // three lists of the cast
        kGroup3,
        kGroup4,
        kGroupNum,
    };
    // How a condition is tested: a change of one member, or the number of
    // members for which it holds.
    enum Test { kTestBecameTrue, kTestBecameFalse, kTestMore, kTestLess, kTestNum };
    enum ConditionKind {
        kAlways,        // only counted
        kFlag1,         // bit 1 of the first flag word of the cast: it is out
        kFlag14,        // bits 12 to 17: of the second word. Bit 14: stamina break
        kFlag19,        // it is hypnotized
        kFlag12,        // it is being hypnotized; became false: bit 13, it recovers from that
        kBossShotOut,   // 5, 7 and 10: the large shot of a raid boss. It is out
        kOnStage,       // the member is on the stage of the condition
        kBossHitByShot,
        kFlag16,
        kNotFlag19,
        kBossShotUnbroken,  // the shot is over and was not broken
        kBossStage,     // styles 4 and 5, no guards left: the member is on the stage of the boss
        kOtherStage,    // the same, but it is on another stage
        kStageState,    // styles 4 and 5: the guard of the stage of the member is in the battle
        kFlag17,
        kConditionNum,
    };

    // One condition with what has happened to it.
    struct Condition {
        int index;      // of the talk among the auto talks
        int done;       // times it has acted
        int count;      // times it has held
        int action;
        int times;      // acts when it holds for this time, 0: always
        int test;
        int kind;
        int number;
        int stage;
        int group;
        int cast;
        int delay;      // in frames
        int flags;      // 1: not twice in a row
    };

    // An action that waits for its delay.
    struct Pending {
        int index;
        int player;     // of the member that changed, -1 for the counting tests
        int action;
        float delay;    // in seconds
        float time;
    };

    typedef int (QuestAutoTalk::*TestFunc)(const Condition& condition, int act);

    QuestAutoTalk();
    virtual ~QuestAutoTalk();

    void Load();    // 0x1407b4190 reads the conditions of the quest
    void Update();  // 0x1407b44c0
    void Clear();   // 0x1401d9360 (folded with HudMessageObserver::ClearRequests)

private:
    int TestBecameTrue(const Condition& condition, int act);   // 0x1407b47a0
    int TestBecameFalse(const Condition& condition, int act);  // 0x1407b4bc0
    int TestMore(const Condition& condition, int act);         // 0x1407b4fd0
    int TestLess(const Condition& condition, int act);         // 0x1407b47b0

    // Whether all bits of `mask` were set or cleared since the last frame.
    static int IsFlagChanged2fc(Cast::EventCast* cast, unsigned int mask, int set);  // 0x1407b4330
    static int IsFlagChanged2f8(Cast::EventCast* cast, unsigned int mask, int set);  // 0x1407b4370
    void Queue(const Condition& condition, Cast::EventCast* cast);                   // 0x1407b43b0
    Cast::EventCast* GetMember(int group, const Condition& condition, int index);    // 0x1407b47c0
    int HasChanged(const Condition& condition, Cast::EventCast* cast, int set);      // 0x1407b48c0
    int TestChange(const Condition& condition, int act, int set);                    // 0x1407b4bd0
    int TestCount(const Condition& condition, int act, int more);                    // 0x1407b4d20

    std::vector<Condition> m_conditions08;  // 0x08..0x1f
    std::vector<Pending> m_pending20;       // 0x20..0x37
    TestFunc m_tests38[kTestNum];           // 0x38..0x57
    int m_last58;                           // 0x58 the last talk that acted, -1 = none
    Monitor m_monitor;                      // 0x60..0x87
};
static_assert(sizeof(QuestAutoTalk::Condition) == 0x34, "size of a condition");
static_assert(sizeof(QuestAutoTalk::Pending) == 0x14, "size of a waiting action");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
