#pragma once
#include <cstring>
#include <vector>

namespace XG {
namespace Game {
namespace Quest {

class DialogueMob;
struct DialogueRecord;

// RTTI QuestDialogueTalk (vtable 0x141109818). Exchanges between fighters:
// Update looks for a fighter with somebody near or in front of him, Start
// picks one of the exchanges in the file that fits the group and hands all
// its lines to QuestTalkManager at once. GUESS: method and member names.
class QuestDialogueTalk {
public:
    enum { kSpeakerCount = 5 };
    enum Kind {
        kKind_Face,     // two opponents have each other as target
        kKind_Attack,   // the fighter has a target
        kKind_Down,     // the fighter goes down
        kKindCount
    };
    enum Flags {
        kFlag_AnyFace = 1,
        kFlag_AllKinds = 2
    };

    // -1 stands for nobody, for the costume also for any.
    struct Speaker {
        int chara;
        int costume;
        int face;
        Speaker() { Clear(); }
        Speaker(int chara_, int costume_, int face_)
            : chara(chara_), costume(costume_), face(face_) {}
        void Clear() {
            chara = -1;
            costume = -1;
            face = -1;
        }
        void Set(const Speaker* other) {
            if (other) {
                chara = other->chara;
                costume = other->costume;
                face = other->face;
            }
        }
        bool Equals(const Speaker& other) const {
            return chara == other.chara && costume == other.costume && face == other.face;
        }
        int Matches(const Speaker* other) const;  // 0x1407bd0d0
    };

    // The group that is looked at, the first one is the fighter himself.
    struct Group {
        Speaker speakers[kSpeakerCount];
        int charas[kSpeakerCount];  // without the replacement of CL4
        int kind;
        Group() { Clear(); }
        void Clear() {
            for (int i = 0; i < kSpeakerCount; ++i) {
                speakers[i].Clear();
                charas[i] = -1;
            }
            kind = -1;
        }
        void Set(const DialogueRecord* record, int kind_);  // 0x1407bcb10
    };

    // A group that has had its exchange.
    struct Used {
        Speaker speakers[kSpeakerCount];
        int count;
        int kinds[kKindCount];
        int flags;
        int Fits(const Speaker* group) const;  // 0x1407bd110
        int Take(const Speaker& speaker, const Speaker& member, int* taken) const;
        Used() { std::memset(kinds, 0, sizeof(kinds)); }
    };

    struct Line {
        int speaker;  // number in the group
        int name;     // offset of the message name
        Line() : speaker(-1), name(-1) {}
    };

    // An exchange of the file with the speakers put in.
    struct Candidate {
        int used[kSpeakerCount];
        Line lines[kSpeakerCount];
        Speaker speakers[kSpeakerCount];
        int charas[kSpeakerCount];
        Candidate() {
            for (int i = 0; i < kSpeakerCount; ++i) {
                used[i] = 0;
                lines[i].speaker = -1;
                lines[i].name = -1;
                speakers[i].Clear();
            }
        }
    };

    QuestDialogueTalk();
    virtual ~QuestDialogueTalk();
    // Notes that a group has had an exchange, so that it does not come again.
    // Action 70 of the scripts uses this to keep one from starting.
    void AddUsed(const Speaker* group, int kind, int flags);  // 0x1407bb750
    void Update();                                            // 0x1407bc720

private:
    int Start(int kind);                                      // 0x1407bb950
    void GetSpeaker(int index, Speaker* speaker, int* chara);  // 0x1407bcd10
    DialogueMob* FindPartner(int index);                      // 0x1407bce00

    Group m_group08;
    std::vector<Used> m_used60;
};
static_assert(sizeof(QuestDialogueTalk) == 0x78, "size from the allocation");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
