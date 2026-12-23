#pragma once
#include <cstring>
#include <vector>

namespace XG {
namespace Game {
namespace Quest {

class CommonTalkMob;

// RTTI QuestCommonTalk (vtable 0x1411096c0). The short remarks of the fighters
// in a mission: Update looks for situations (little life, a partner is down,
// time runs out and so on), Say picks a line for them out of Common.ttc and
// hands it to QuestTalkManager. A remark for a situation comes once for each
// fighter of the list. GUESS: method and member names.
class QuestCommonTalk {
public:
    enum { kFighterCount = 100, kSituationCount = 18, kMemberCount = 14 };

    // Who speaks; -1 fits everything.
    struct Speaker {
        int chara;
        int costume;
        int index;
        Speaker() { Clear(); }
        void Clear() {
            chara = -1;
            costume = -1;
            index = -1;
        }
        bool Fits(int chara_, int costume_) const {
            return chara == chara_ && (costume < 0 || costume_ < 0 || costume == costume_);
        }
    };

    QuestCommonTalk();                 // 0x1407b8040
    virtual ~QuestCommonTalk();        // inlined into the deleting destructor 0x1407b8940
    virtual void Clear();              // 0x1407b98e0
    virtual void Release();            // 0x1407b90a0

    // A line of the quest itself (table 0xc) that replaces the common ones.
    void AddLine(int chara, int costume, int unknown, int situation, int line, int talk);  // 0x1407b89a0
    void SetSaid(int chara, int costume, int unknown, int situation);    // 0x1407b8a10
    void Update();                                                       // 0x1407b8a90
    void ClearSaid(int chara, int costume, int unknown, int situation);  // 0x1407b9010
    Speaker* GetSpeaker(int index);                                      // 0x1407b98d0
    void SetSpeaker(int index, int chara, int costume, int player);      // 0x1407ba470
    // One of the fighters that may speak. side: 1 own side, 2 the other, 0 all.
    void SayByAny(int situation, int side, int unknown);                 // 0x1407ba490
    void Say(CommonTalkMob* mob, int situation, int unknown30, int unknown28, int unknown50);  // 0x1407bac00

private:
    struct Fighter {
        Speaker speaker;
        int said[kSituationCount];
        Fighter() { std::memset(said, 0, sizeof(said)); }
        void Clear() {
            speaker.Clear();
            std::memset(said, 0, sizeof(said));
        }
    };
    struct Line {
        int chara;
        int costume;
        int unknown08;
        int situation;
        int line;
        int talk;
    };
    // Player and the damage that adds up while one hit follows the other.
    struct Member {
        int index;
        float damage;
        float step;
        Member() : index(0), damage(0.0f), step(0.0f) {}
        void Clear() {
            index = 0;
            damage = 0.0f;
            step = 0.0f;
        }
    };

    int sub_1407ba130(int condition, int index);  // not read
    void SayLine(int chara, int costume, int index, int face, int busy, int situation,
                 int unknown30, int unknown28, int unknown50, int repeat);  // 0x1407ba660
    void InitMembers();                                                     // 0x1407bad30

    Fighter m_fighters08[kFighterCount];
    Speaker m_speaker20d8;             // of the last remark, as are the next two
    int m_fighter20e4;                 // also picks the message table (0x1a + number)
    int m_situation20e8;
    std::vector<int> m_lines20f0;      // lines that were found
    std::vector<Line> m_own2108;
    Member m_members2120[kMemberCount];
    int m_hasMembers21c8;
};
static_assert(sizeof(QuestCommonTalk) == 0x21d0, "size from the allocation");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
