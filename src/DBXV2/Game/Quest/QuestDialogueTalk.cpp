#include "XG/Heap.h"
#include "Game/Quest/QuestDialogueTalk.h"
#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Game/Common/Message/File.h"
#include "Game/Quest/QuestCommonTalk.h"
#include "Game/Quest/QxdProc.h"
#include "XG/TimeBase.h"

namespace XG {
namespace Game {
namespace Quest {
class DialogueCast;
}
}
}

XG::Game::Quest::DialogueCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
int CharCodeToId(const char* code);
const char* GetCharacterCode(int id);

namespace Quest {

// Views of other quest and battle types, only what this file uses.
class DialogueSpec {
public:
    int GetChara();                 // 0x1400431a0 (folded)
};

class DialogueCast {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29(); virtual void vf30(); virtual void vf31();
    virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39();
    virtual void vf40(); virtual void vf41(); virtual void vf42(); virtual void vf43();
    virtual void vf44(); virtual void vf45(); virtual void vf46(); virtual void vf47();
    virtual void vf48(); virtual void vf49(); virtual void vf50(); virtual void vf51();
    virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
    virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59();
    virtual void vf60(); virtual void vf61(); virtual void vf62(); virtual void vf63();
    virtual void vf64(); virtual void vf65(); virtual void vf66(); virtual void vf67();
    virtual void vf68(); virtual void vf69(); virtual void vf70(); virtual void vf71();
    virtual void vf72(); virtual void vf73(); virtual void vf74(); virtual void vf75();
    virtual void vf76(); virtual void vf77(); virtual void vf78(); virtual void vf79();
    virtual void vf80(); virtual void vf81(); virtual void vf82(); virtual void vf83();
    virtual void vf84(); virtual void vf85(); virtual void vf86();
    virtual int GetStage();         // [87] +0x2b8, GUESS: the stage it is on
    int GetPlayerIndex();           // 0x1407de420
    int GetTeam() const { return m_team34c; }

    unsigned char m_unknown008[0x38];
    DialogueSpec m_spec40;
    unsigned char m_unknown041[0x29b];
    int m_side2dc;
    unsigned char m_unknown2e0[0x18];
    unsigned int m_flags2f8;
    unsigned char m_unknown2fc[8];
    unsigned int m_flags304;
    unsigned char m_unknown308[0x44];
    int m_team34c;
    unsigned char m_unknown350[0x18];
    int m_face368;
    unsigned char m_unknown36c[0x88];
    int m_formFace3f4;
    unsigned char m_unknown3f8[0x70];
    unsigned int m_flags468;
};

class DialogueMob {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29(); virtual void vf30(); virtual void vf31();
    virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39();
    virtual void vf40(); virtual void vf41(); virtual void vf42(); virtual void vf43();
    virtual void vf44(); virtual void vf45(); virtual void vf46(); virtual void vf47();
    virtual void vf48(); virtual void vf49(); virtual void vf50(); virtual void vf51();
    virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
    virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59();
    virtual void vf60(); virtual void vf61();
    virtual int vf62();             // +0x1f0
    virtual void vf63(); virtual void vf64();
    virtual int vf65();             // +0x208

    int GetSlot() const { return m_slot44; }
    const Eva::EmVector& GetPosition() const {
        return *reinterpret_cast<const Eva::EmVector*>(m_position1a70);
    }
    int HasTarget() const {
        return static_cast<unsigned int>(m_targetKind2134) <= 1 && m_target2020 != nullptr;
    }
    DialogueMob* GetTarget() const {
        if (m_targetKind2134 >= 2) {
            return nullptr;
        }
        if (m_targetKind2134 < 0) {
            return nullptr;
        }
        return m_target2020;
    }

    unsigned char m_unknown0008[0x3c];
    int m_slot44;
    unsigned char m_unknown0048[0x74];
    int m_chara0bc;
    int m_costume0c0;
    unsigned char m_unknown00c4[0x1a70 - 0xc4];
    float m_position1a70[4];
    unsigned char m_unknown1a80[0x2020 - 0x1a80];
    DialogueMob* m_target2020;
    unsigned char m_unknown2028[0x10c];
    int m_targetKind2134;
    unsigned char m_unknown2138[0x1c8];
    int m_event2300;                // index of its cast member
};

// One exchange of the file, 0x74 bytes. GUESS: names.
struct DialogueRecord {
    int m_unknown00;
    QuestDialogueTalk::Speaker first;
    QuestDialogueTalk::Speaker others[4];
    int kind;
    int stageFrom;                  // -1: no limit
    int stageTo;
    QuestDialogueTalk::Line lines[5];

    QuestDialogueTalk::Speaker GetSpeaker(int index) const {
        if (index == 0) {
            return QuestDialogueTalk::Speaker(first.chara, first.costume, first.face);
        }
        return QuestDialogueTalk::Speaker(others[index - 1].chara, others[index - 1].costume,
                                          others[index - 1].face);
    }
    int GetPartnerCount() const {
        int count = 0;
        for (int i = 0; i < 4; ++i) {
            if (others[i].chara >= 0) {
                ++count;
            }
        }
        return count;
    }
};

class DialogueFile {
public:
    int GetCount(int chara, int kind);                   // 0x1407fc3a0
    DialogueRecord* GetRecords(int chara, int index);    // 0x1407fc3e0
    const char* GetName(int offset);                     // 0x1407fc380
};

class DialogueFiles {
public:
    const Common::Message::MsgData* GetMessages(int slot);  // 0x140800870
    DialogueFile* GetDialogues();                           // 0x1407fd660
};

class DialogueCasts {
public:
    DialogueCast* sub_1407e33f0(int index);  // a member that takes part
};

class DialogueTalks {
public:
    QuestCommonTalk* GetCommonTalk();   // 0x140022660 (folded)
};

struct DialogueQuest {
    unsigned char m_unknown000[0xa0];
    int m_category0a0;
    int m_quest0a4;
    unsigned char m_unknown0a8[0x858];
    DialogueFiles* m_files900;
    unsigned char m_unknown908[0x20];
    QxdProc* m_qxd928;
    unsigned char m_unknown930[0x10];
    DialogueTalks* m_talks940;
    unsigned char m_unknown948[0x18];
    DialogueCasts* m_casts960;
    int GetCategory() const { return m_category0a0 >= 0x13 ? 0x12 : m_category0a0; }
};

struct DialogueBattle {
    unsigned char m_unknown0000[0x3a58];
    DialogueMob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0x6f20 - 0x3ac8];
    int m_stage6f20;
    int GetStage() const { return m_stage6f20; }
    int sub_140156480(int a, int b);  // the two are on the same side
    DialogueMob* GetMob(int index) {
        DialogueMob* mob = nullptr;
        if (static_cast<unsigned int>(index) < 14) {
            mob = m_mobs3a58[index];
        }
        return mob;
    }
};

extern DialogueQuest* g_1415681b8;
extern DialogueBattle* g_1415681c0;
void sub_140183ff0(const char* format, ...);  // debug print
int GetPlayerCount();
DialogueMob* sub_140815db0(int index);        // the fighter of a cast member
DialogueCast* sub_1408147f0(DialogueMob* mob);
int sub_1408183e0(DialogueMob* mob);          // cannot speak now
int sub_140814ee0(int face);                  // to the number in the file
int sub_140815300(int face);                  // and back
int sub_140818610(int chara, int costume);
// Hands a line to QuestTalkManager.
void sub_140819930(int table, int line, int priority, int speaker, int state, int reserve,
                   int wait, int costume, int face, int cast, int value);

QuestDialogueTalk::QuestDialogueTalk() {
    m_group08.Clear();
    m_used60.clear();
}

QuestDialogueTalk::~QuestDialogueTalk() {
    m_group08.Clear();
    m_used60.clear();
}

void QuestDialogueTalk::AddUsed(const Speaker* group, int kind, int flags) {
    if (!group) {
        return;
    }
    for (std::vector<Used>::iterator it = m_used60.begin(); it != m_used60.end(); ++it) {
        if (it->Fits(group)) {
            it->flags |= flags;
            if (flags & kFlag_AllKinds) {
                for (int i = 0; i < kKindCount; ++i) {
                    it->kinds[i] = 1;
                }
            }
            it->kinds[kind] = 1;
            return;
        }
    }
    Used used;
    for (int i = 0; i < kSpeakerCount; ++i) {
        used.speakers[i].Set(&group[i]);
    }
    used.flags = flags;
    used.kinds[kind] = 1;
    if (flags & kFlag_AllKinds) {
        for (int i = 0; i < kKindCount; ++i) {
            used.kinds[i] = 1;
        }
    }
    used.count = 0;
    for (int i = 0; i < kSpeakerCount; ++i) {
        if (used.speakers[i].chara >= 0) {
            ++used.count;
        }
    }
    m_used60.push_back(used);
}

int QuestDialogueTalk::Start(int kind) {
    QxdQuest* quest =
        g_1415681b8->m_qxd928->FindQuest(g_1415681b8->GetCategory(), g_1415681b8->m_quest0a4);
    if (!quest) {
        return 0;
    }
    int part = *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(quest) + 0x14);
    DialogueFiles* files = g_1415681b8->m_files900;
    if (!files) {
        return 0;
    }
    DialogueFile* file = files->GetDialogues();
    if (!file) {
        return 0;
    }
    if (static_cast<unsigned int>(kind) > kKind_Down) {
        return 0;
    }
    int record_count = file->GetCount(m_group08.speakers[0].chara, kind);
    if (record_count <= 0) {
        return 0;
    }
    int partner_count = 0;
    for (int i = 1; i < kSpeakerCount; ++i) {
        if (m_group08.speakers[i].chara >= 0) {
            ++partner_count;
        }
    }
    if (partner_count == 0) {
        return 0;
    }

    Group group;
    group.kind = kind;
    std::vector<Candidate> candidates;
    DialogueRecord* records = file->GetRecords(m_group08.speakers[0].chara, 0);
    if (!records) {
        return 0;
    }
    for (int i = 0; i < record_count; ++i) {
        const DialogueRecord& record = records[i];
        if (record.kind != kind) {
            continue;
        }
        // Each group has an exchange of a kind only once.
        group.Set(&record, kind);
        bool done = false;
        for (std::vector<Used>::iterator it = m_used60.begin(); it != m_used60.end(); ++it) {
            if (it->Fits(group.speakers) && it->kinds[kind]) {
                done = true;
                break;
            }
        }
        if (done) {
            continue;
        }

        Candidate candidate;
        if (!record.first.Matches(&m_group08.speakers[0])) {
            continue;
        }
        if (record.first.costume < 0 &&
            sub_140818610(m_group08.speakers[0].chara, m_group08.speakers[0].costume)) {
            continue;
        }
        candidate.speakers[0].Set(&m_group08.speakers[0]);
        candidate.charas[0] = m_group08.charas[0];
        int needed = record.GetPartnerCount();
        if (needed < 5 && partner_count < needed) {
            continue;
        }
        int found[kSpeakerCount] = {};
        int wrong = 0;
        for (int j = 0; j < partner_count; ++j) {
            if (wrong) {
                break;
            }
            int chara = m_group08.charas[j + 1];
            const Speaker* speaker = &m_group08.speakers[j + 1];
            for (int k = 0; k < needed; ++k) {
                if (found[k] || !record.others[k].Matches(speaker)) {
                    continue;
                }
                if (record.others[k].costume < 0 &&
                    sub_140818610(speaker->chara, speaker->costume)) {
                    wrong = 1;
                    break;
                }
                candidate.speakers[k + 1].Set(speaker);
                candidate.charas[k + 1] = chara;
                found[k] = 1;
                break;
            }
        }
        if (wrong) {
            continue;
        }
        int complete = 1;
        for (int k = 0; k < needed; ++k) {
            complete = found[k] ? complete : 0;
        }
        if (!complete) {
            continue;
        }

        // The part of the story that the quest belongs to, as a number that
        // grows with the story. As the end, part 3 counts one further.
        int now = part;
        int from = record.stageFrom;
        int to = record.stageTo;
        switch (now) {
        case 0: now = 99; break;
        case 1: now = 19; break;
        case 2: now = 20; break;
        case 3: now = 21; break;
        case 4: now = 23; break;
        case 5: now = 24; break;
        case 6: now = 25; break;
        case 7: now = 26; break;
        case 8: now = 27; break;
        case 9:
        case 10:
        case 11:
        case 12: now = 30; break;
        case 13: now = 28; break;
        }
        switch (from) {
        case 0: from = 99; break;
        case 1: from = 19; break;
        case 2: from = 20; break;
        case 3: from = 21; break;
        case 4: from = 23; break;
        case 5: from = 24; break;
        case 6: from = 25; break;
        case 7: from = 26; break;
        case 8: from = 27; break;
        case 9:
        case 10:
        case 11:
        case 12: from = 30; break;
        case 13: from = 28; break;
        }
        switch (to) {
        case 0: to = 99; break;
        case 1: to = 19; break;
        case 2: to = 20; break;
        case 3: to = 22; break;
        case 4: to = 23; break;
        case 5: to = 24; break;
        case 6: to = 25; break;
        case 7: to = 26; break;
        case 8: to = 27; break;
        case 9:
        case 10:
        case 11:
        case 12: to = 30; break;
        case 13: to = 28; break;
        }
        if (from >= 0 && now < from) {
            continue;
        }
        if (to >= 0 && now >= to) {
            continue;
        }
        for (int k = 0; k < needed + 1; ++k) {
            if (k >= kSpeakerCount) {
                break;
            }
            candidate.lines[k] = record.lines[k];
            candidate.used[k] = 1;
        }
        candidates.push_back(candidate);
    }

    unsigned int count = static_cast<unsigned int>(candidates.size());
    if (count == 0) {
        return 0;
    }
    unsigned int pick = 0;
    if (count > 1) {
        const unsigned int seed = static_cast<unsigned int>(XG::GetTimeBaseCount());
        Eva::EmRandom random(seed);
        pick = random.GetInt() % count;
    }
    group.Clear();
    group.kind = kind;
    const Candidate& candidate = candidates[pick];
    for (int i = 0; i < kSpeakerCount; ++i) {
        if (!candidate.used[i] || static_cast<unsigned int>(candidate.lines[i].speaker) > 4) {
            continue;
        }
        const char* name = file->GetName(candidate.lines[i].name);
        if (!name || !*name) {
            return 0;
        }
        DialogueFiles* message_files = g_1415681b8->m_files900;
        if (!message_files) {
            return 0;
        }
        const Common::Message::MsgData* messages = message_files->GetMessages(0xf);
        if (!messages) {
            return 0;
        }
        int line = Common::Message::MsgData::FindPrefixA(messages, name);
        if (line < 0) {
            return 0;
        }
        // The one that goes down does not get his remark as well.
        DialogueTalks* talks = g_1415681b8->m_talks940;
        if (talks) {
            QuestCommonTalk* common = talks->GetCommonTalk();
            const Speaker* speaker = &candidate.speakers[i];
            if (common && speaker && kind == kKind_Down) {
                DialogueBattle* battle = g_1415681c0;
                for (int j = 0; j < GetPlayerCount(); ++j) {
                    DialogueCast* cast = sub_1408147f0(battle->GetMob(j));
                    if (cast && cast->m_spec40.GetChara() == speaker->chara &&
                        !(cast->m_flags468 & 2) && (cast->m_flags2f8 & 2)) {
                        common->SetSaid(speaker->chara, speaker->costume, speaker->face, 13);
                        break;
                    }
                }
            }
        }
        sub_140183ff0("QuestDialogueTalk:[%d]%s", line, file->GetName(candidate.lines[i].name));
        int number = candidate.lines[i].speaker;
        int chara = candidate.charas[number];
        Speaker speaker = candidate.speakers[number];
        sub_140819930(0xf, line, 10, chara, 0, -1, 1, speaker.costume,
                      sub_140815300(speaker.face), -1, 0);
        group.speakers[i].Set(&speaker);
        group.charas[i] = chara;
    }
    AddUsed(group.speakers, kind, 0);
    return 1;
}

void QuestDialogueTalk::Update() {
    DialogueBattle* battle = g_1415681c0;
    for (int i = 0; i < GetPlayerCount(); ++i) {
        m_group08.Clear();
        DialogueMob* mob = battle->GetMob(i);
        if (!mob || mob->vf65() || sub_1408183e0(mob)) {
            continue;
        }
        DialogueCast* cast = QmlIdToEventCast(mob->m_event2300);
        if (!cast || (cast->m_flags304 & 0x400) || !GetCharacterCode(mob->m_chara0bc)) {
            continue;
        }
        int index = mob->m_event2300;
        GetSpeaker(index, &m_group08.speakers[0], &m_group08.charas[0]);
        for (int j = 1; j < kSpeakerCount; ++j) {
            DialogueMob* partner = FindPartner(index);
            if (partner) {
                GetSpeaker(partner->m_event2300, &m_group08.speakers[j], &m_group08.charas[j]);
            }
        }
        if (!(cast->m_flags468 & 2) && (cast->m_flags2f8 & 2)) {
            if (Start(kKind_Down)) {
                continue;
            }
        }
        if (!mob->HasTarget() || sub_1408183e0(mob->m_target2020)) {
            continue;
        }
        if (Start(kKind_Attack)) {
            continue;
        }

        // Without partners, but with an opponent who looks back.
        m_group08.Clear();
        if (!mob->GetTarget()->HasTarget() || mob->GetTarget()->GetTarget() != mob) {
            continue;
        }
        if (battle->sub_140156480(mob->GetSlot(), mob->GetTarget()->GetSlot())) {
            continue;
        }
        int own = mob->m_event2300;
        int other = mob->GetTarget()->m_event2300;
        DialogueCast* own_cast = QmlIdToEventCast(own);
        DialogueCast* other_cast = QmlIdToEventCast(other);
        if (!own_cast || !other_cast) {
            continue;
        }
        if (own_cast->GetTeam() != mob->GetSlot() ||
            other_cast->GetTeam() != mob->GetTarget()->GetSlot()) {
            continue;
        }
        GetSpeaker(own, &m_group08.speakers[0], &m_group08.charas[0]);
        GetSpeaker(other, &m_group08.speakers[1], &m_group08.charas[1]);
        Start(kKind_Face);
    }
}

void QuestDialogueTalk::Group::Set(const DialogueRecord* record, int kind_) {
    for (int i = 0; i < kSpeakerCount; ++i) {
        const Speaker& speaker = record->GetSpeaker(i);
        speakers[i].Set(&speaker);
        charas[i] = speaker.chara;
    }
    kind = kind_;
}

void QuestDialogueTalk::GetSpeaker(int index, Speaker* speaker, int* chara) {
    if (!speaker) {
        return;
    }
    DialogueBattle* battle = g_1415681c0;
    DialogueCast* cast = QmlIdToEventCast(index);
    if (!cast || cast->GetStage() != battle->GetStage()) {
        return;
    }
    DialogueMob* mob = sub_140815db0(index);
    if (!mob) {
        return;
    }
    int id = mob->m_chara0bc;
    if (id == CharCodeToId("CL4")) {
        id = CharCodeToId("CL3");
    }
    speaker->chara = id;
    *chara = mob->m_chara0bc;
    speaker->costume = mob->m_costume0c0;
    speaker->face = sub_140814ee0(!mob->vf62() ? cast->m_face368 : cast->m_formFace3f4);
}

DialogueMob* QuestDialogueTalk::FindPartner(int index) {
    DialogueQuest* quest = g_1415681b8;
    DialogueBattle* battle = g_1415681c0;
    DialogueCast* cast = QmlIdToEventCast(index);
    if (!cast || cast->GetStage() != battle->GetStage()) {
        return nullptr;
    }
    DialogueMob* mob = sub_140815db0(index);
    if (!mob) {
        return nullptr;
    }
    for (int i = 0; i < GetPlayerCount(); ++i) {
        DialogueCast* other = quest->m_casts960 && i >= 0 && i < GetPlayerCount()
                                  ? quest->m_casts960->sub_1407e33f0(i)
                                  : nullptr;
        if (!other || !(other->m_flags2f8 & 4) || cast->GetStage() != other->GetStage() ||
            cast->m_side2dc != other->m_side2dc) {
            continue;
        }
        DialogueMob* partner = sub_140815db0(other->GetPlayerIndex());
        if (!partner || partner->vf62() || partner->vf65() || sub_1408183e0(partner)) {
            continue;
        }
        Eva::EmVector way = partner->GetPosition() - mob->GetPosition();
        if (way.x * way.x + way.y * way.y + way.z * way.z > 625.0f) {
            continue;
        }
        Speaker speaker;
        int chara;
        GetSpeaker(partner->m_event2300, &speaker, &chara);
        bool known = false;
        for (int j = 0; j < kSpeakerCount; ++j) {
            if (m_group08.speakers[j].Equals(speaker)) {
                known = true;
                break;
            }
        }
        if (!known) {
            return partner;
        }
    }
    return nullptr;
}

int QuestDialogueTalk::Speaker::Matches(const Speaker* other) const {
    if (other && other->chara == chara && other->face == face &&
        (other->costume < 0 || costume < 0 || other->costume == costume)) {
        return 1;
    }
    return 0;
}

// taken: this member of the group already stands for another speaker.
inline int QuestDialogueTalk::Used::Take(const Speaker& speaker, const Speaker& member,
                                         int* taken) const {
    if (member.chara < 0 || *taken || speaker.chara != member.chara) {
        return 0;
    }
    if (speaker.costume >= 0 && member.costume >= 0 && speaker.costume != member.costume) {
        return 0;
    }
    if ((flags & kFlag_AnyFace) || speaker.face == member.face) {
        *taken = 1;
        return 1;
    }
    return 0;
}

int QuestDialogueTalk::Used::Fits(const Speaker* group) const {
    if (group) {
        int found = 0;
        int taken[kSpeakerCount] = {};
        for (int i = 0; i < kSpeakerCount; ++i) {
            if (speakers[i].chara < 0) {
                continue;
            }
            for (int j = 0; j < kSpeakerCount; ++j) {
                if (Take(speakers[i], group[j], &taken[j])) {
                    ++found;
                    break;
                }
            }
        }
        if (found == count) {
            return 1;
        }
    }
    return 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
