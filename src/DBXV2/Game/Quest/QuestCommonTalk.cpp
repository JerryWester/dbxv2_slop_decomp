#include "XG/Heap.h"
#include "Game/Quest/QuestCommonTalk.h"
#include "Eva/EmRandom.h"
#include "Game/Common/Message/File.h"
#include "Game/Quest/QxdProc.h"
#include "XG/TimeBase.h"

namespace XG {
namespace Game {
namespace Quest {
class CommonTalkCast;
}
}
}

XG::Game::Quest::CommonTalkCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {

// Views of other quest and battle types, only what this file uses.
class CommonTalkSpec {
public:
    int GetChara();                 // 0x1400431a0 (folded)
    int GetCostume();               // 0x1400433d0 (folded)
};

class CommonTalkCast {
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
    virtual void vf36();
    virtual CommonTalkMob* GetMob();    // [37] +0x128
    virtual void vf38(); virtual void vf39();
    virtual void vf40(); virtual void vf41(); virtual void vf42(); virtual void vf43();
    virtual void vf44(); virtual void vf45(); virtual void vf46(); virtual void vf47();
    virtual void vf48(); virtual void vf49(); virtual void vf50(); virtual void vf51();
    virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
    virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59();
    virtual void vf60(); virtual void vf61(); virtual void vf62(); virtual void vf63();
    virtual void vf64(); virtual void vf65(); virtual void vf66();
    virtual int vf67();             // +0x218
    virtual void vf68(); virtual void vf69(); virtual void vf70(); virtual void vf71();
    virtual void vf72(); virtual void vf73(); virtual void vf74(); virtual void vf75();
    virtual void vf76(); virtual void vf77(); virtual void vf78(); virtual void vf79();
    virtual void vf80(); virtual void vf81();
    virtual int vf82();             // +0x290, index of another member
    int GetPlayerIndex();           // 0x1407de420
    int IsActionDone();             // 0x1407de8c0

    unsigned char m_unknown008[0x38];
    CommonTalkSpec m_spec40;
    unsigned char m_unknown041[0x297];
    int m_role2d8;
    unsigned char m_unknown2dc[0x1c];
    unsigned int m_flags2f8;
    unsigned int m_flags2fc;
    unsigned char m_unknown300[4];
    unsigned int m_flags304;
    float m_life308;
    unsigned char m_unknown30c[8];
    float m_lifeMax314;
    unsigned char m_unknown318[0x34];
    int m_team34c;
    unsigned char m_unknown350[0x18];
    int m_face368;
    unsigned char m_unknown36c[0x88];
    int m_formFace3f4;
    unsigned char m_unknown3f8[0x64];
    float m_lastLife45c;
    unsigned char m_unknown460[8];
    unsigned int m_flags468;
};

class CommonTalkMob {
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
    int GetControlKind();           // 0x1400c9340
    int GetSlot() const { return m_slot44; }

    unsigned char m_unknown0008[0x3c];
    int m_slot44;
    unsigned char m_unknown0048[0x1fd8];
    CommonTalkMob* m_target2020;
    unsigned char m_unknown2028[0x10c];
    unsigned int m_unknown2134;
    unsigned char m_unknown2138[0x1c8];
    int m_event2300;                // index of its cast member
};

// The file Common.ttc: for each character the situations, for each of them the
// remarks. GUESS: names.
struct CommonTalkRemark {
    int chara;
    int costume;
    int face;
    int situation;
    int condition;
    int names[5];
};
struct CommonTalkGroup {
    int count;
    int unknown04;
    int unknown08;
    int kind;                       // character or situation
};
class CommonTalkFile {
public:
    CommonTalkGroup* GetChara(int index);                          // 0x1407fc520
    CommonTalkGroup* GetSituation(int chara, int index);           // 0x1407fc550
    CommonTalkRemark* GetRemark(int chara, int situation, int index);  // 0x1407fc490
    const char* GetName(int offset);                               // 0x1407fc380

    unsigned char m_unknown00[8];
    int m_count08;
};

class CommonTalkFiles {
public:
    const Common::Message::MsgData* GetMessages(int slot);         // 0x140800870
    CommonTalkFile* GetCommonTalk();                               // 0x1407fd690
    // The slots 0x1a to 0x7e are the tables of the common talks.
    const Common::Message::MsgData* GetCommonMessages(int index) {
        int slot = index + 0x1a;
        if (static_cast<unsigned int>(slot - 0x1a) <= 100) {
            return GetMessages(slot);
        }
        return nullptr;
    }
};

struct CommonTalkQuest {
    unsigned char m_unknown000[0xa0];
    int m_category0a0;
    int m_quest0a4;
    unsigned char m_unknown0a8[0x858];
    CommonTalkFiles* m_files900;
    unsigned char m_unknown908[0x20];
    QxdProc* m_qxd928;
    int GetCategory() const { return m_category0a0 >= 0x13 ? 0x12 : m_category0a0; }
};

class CommonTalkSelect {
public:
    int GetIndex();                 // 0x140092050
};

class CommonTalkTimer {
public:
    float sub_14017aaa0();          // time that went by
    float sub_14017aa90();          // time limit
};

struct CommonTalkBattle {
    unsigned char m_unknown0000[0x58];
    CommonTalkTimer m_timer58;
    unsigned char m_unknown0059[0x23];
    CommonTalkSelect m_select7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    CommonTalkMob* m_mobs3a58[14];
    int sub_140156480(int a, int b);  // the two are on the same side
    int IsOnOwnSide(int slot) { return sub_140156480(m_select7c.GetIndex(), slot); }
    CommonTalkMob* GetMob(int index) {
        CommonTalkMob* mob = nullptr;
        if (static_cast<unsigned int>(index) < 14) {
            mob = m_mobs3a58[index];
        }
        return mob;
    }
};

extern CommonTalkQuest* g_1415681b8;
extern CommonTalkBattle* g_1415681c0;
void sub_140183ff0(const char* format, ...);  // debug print
CommonTalkCast* sub_1408147f0(CommonTalkMob* mob);
CommonTalkCast* sub_1408158c0();              // the cast member of the player
int GetPlayerCount();
int sub_140814fd0(int situation);             // from the number in the file
int sub_140815300(int face);
int sub_140818610(int chara, int costume);
// Hands a line to QuestTalkManager.
void sub_140819930(int table, int line, int talk, int speaker, int unknown20, int unknown28,
                   int unknown30, int costume, int face, int cast, int unknown50);

QuestCommonTalk::QuestCommonTalk() {
    QuestCommonTalk::Clear();
}

inline QuestCommonTalk::~QuestCommonTalk() {
    QuestCommonTalk::Release();
}

void QuestCommonTalk::AddLine(int chara, int costume, int unknown, int situation, int line,
                              int talk) {
    Line own;
    own.chara = chara;
    own.costume = costume;
    own.unknown08 = unknown;
    own.situation = situation;
    own.line = line;
    own.talk = talk;
    m_own2108.push_back(own);
}

void QuestCommonTalk::SetSaid(int chara, int costume, int unknown, int situation) {
    for (int i = 0; i < kFighterCount; ++i) {
        if (m_fighters08[i].speaker.Fits(chara, costume) && !m_fighters08[i].said[situation]) {
            m_fighters08[i].said[situation] = 1;
            return;
        }
    }
}

void QuestCommonTalk::Update() {
    CommonTalkBattle* battle = g_1415681c0;
    CommonTalkQuest* quest = g_1415681b8;
    if (!m_hasMembers21c8) {
        m_hasMembers21c8 = 1;
        InitMembers();
    }
    for (int i = 0; i < GetPlayerCount(); ++i) {
        CommonTalkCast* player = sub_1408158c0();
        CommonTalkCast* cast = sub_1408147f0(battle->GetMob(i));
        if (!cast || !player || cast->vf67() || (cast->m_flags304 & 0x40)) {
            continue;
        }
        CommonTalkMob* mob = cast->GetMob();
        if (!mob) {
            continue;
        }
        int same_side = battle->sub_140156480(player->m_team34c, cast->m_team34c);
        cast->m_spec40.GetChara();
        cast->m_spec40.GetCostume();
        if (cast->GetPlayerIndex() != m_members2120[i].index) {
            m_members2120[i].Clear();
            m_members2120[i].index = cast->GetPlayerIndex();
        }
        // The member goes down in this frame.
        if (!(cast->m_flags468 & 2) && (cast->m_flags2f8 & 2)) {
            if (cast->m_role2d8 != 0 && cast->m_role2d8 != 2) {
                if (cast->vf82() == player->GetPlayerIndex()) {
                    SayByAny(11, 1, 0);
                }
                Say(mob, 13, 1, -1, 0);
            } else if (cast == player) {
                CommonTalkCast* other = QmlIdToEventCast(player->vf82());
                if (other) {
                    CommonTalkMob* other_mob = other->GetMob();
                    if (other_mob) {
                        Say(other_mob, 4, 1, -1, 0);
                    }
                }
                SayByAny(16, 1, 0);
            }
        }
        if (cast->IsActionDone()) {
            continue;
        }
        float damage = cast->m_lastLife45c - cast->m_life308;
        if (damage > 0.1f) {
            damage += m_members2120[i].damage;
            m_members2120[i].damage = damage;
            m_members2120[i].step = damage * (1.0f / 300.0f);
        } else {
            damage = m_members2120[i].damage - m_members2120[i].step;
            m_members2120[i].damage = damage;
        }
        if (m_members2120[i].damage < 0.0f) {
            m_members2120[i].damage = 0.0f;
            m_members2120[i].step = 0.0f;
        }
        if ((m_members2120[i].damage + 1.0f) / cast->m_lifeMax314 * 100.0f > 10.0f) {
            m_members2120[i].Clear();
            Say(mob, 5, 1, -1, 0);
        }
        if (!same_side) {
            float rate = cast->m_life308 / cast->m_lifeMax314 * 100.0f;
            if (rate < 60.0f) {
                Say(mob, 1, 1, -1, 0);
            }
            if (rate < 30.0f) {
                Say(mob, 2, 1, -1, 0);
            }
        } else if (cast == player) {
            if (cast->m_life308 / cast->m_lifeMax314 * 100.0f < 50.0f) {
                SayByAny(9, 1, 0);
            }
        }
        if (mob->GetSlot() != battle->m_select7c.GetIndex() && mob->m_unknown2134 <= 1) {
            CommonTalkMob* target = mob->m_target2020;
            if (target && target->GetSlot() == battle->m_select7c.GetIndex() && !same_side) {
                Say(mob, 0, 1, -1, 0);
            }
        }
    }

    // The quest has a time limit and less than a minute is left.
    QxdQuest* data = quest->m_qxd928->FindQuest(quest->GetCategory(), quest->m_quest0a4);
    if (data) {
        for (int i = 0; i < *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(data) + 0x60);
             ++i) {
            if (*reinterpret_cast<short*>(static_cast<unsigned char*>(data->GetData64()) +
                                          i * 0x20) == 0) {
                CommonTalkTimer* timer = &battle->m_timer58;
                if (!timer) {
                    break;
                }
                float time = timer->sub_14017aaa0();
                if (timer->sub_14017aa90() - time < 60.0f) {
                    SayByAny(10, 1, 0);
                }
            }
        }
    }
}

void QuestCommonTalk::ClearSaid(int chara, int costume, int unknown, int situation) {
    for (int i = 0; i < kFighterCount; ++i) {
        if (m_fighters08[i].speaker.Fits(chara, costume) && m_fighters08[i].said[situation]) {
            m_fighters08[i].said[situation] = 0;
            return;
        }
    }
}

void QuestCommonTalk::Release() {
    for (int i = 0; i < kFighterCount; ++i) {
        m_fighters08[i].Clear();
    }
    m_speaker20d8.Clear();
    m_fighter20e4 = -1;
    m_situation20e8 = -1;
    m_lines20f0.clear();
}

QuestCommonTalk::Speaker* QuestCommonTalk::GetSpeaker(int index) {
    return &m_fighters08[index].speaker;
}

void QuestCommonTalk::Clear() {
    for (int i = 0; i < kFighterCount; ++i) {
        m_fighters08[i].Clear();
    }
    m_speaker20d8.Clear();
    m_fighter20e4 = -1;
    m_situation20e8 = -1;
    m_lines20f0.clear();
    m_own2108.clear();
    m_hasMembers21c8 = 1;
}

void QuestCommonTalk::SetSpeaker(int index, int chara, int costume, int player) {
    m_fighters08[index].speaker.chara = chara;
    m_fighters08[index].speaker.costume = costume;
    m_fighters08[index].speaker.index = player;
}

void QuestCommonTalk::SayByAny(int situation, int side, int unknown) {
    CommonTalkBattle* battle = g_1415681c0;
    CommonTalkMob* mobs[14] = {};
    int count = 0;
    for (int i = 0; i < GetPlayerCount(); ++i) {
        CommonTalkMob* mob = battle->GetMob(i);
        if (!mob) {
            continue;
        }
        int kind = mob->GetControlKind();
        if (kind == 0 || kind == 2 || mob->vf62() || mob->vf65()) {
            continue;
        }
        int same_side = battle->IsOnOwnSide(mob->GetSlot());
        if (side == 0) {
        } else if (side == 1) {
            if (!same_side) {
                continue;
            }
        } else if (side == 2) {
            if (same_side) {
                continue;
            }
        }
        CommonTalkCast* cast = sub_1408147f0(mob);
        if (cast && (cast->m_flags2fc & 0x1000000) && !(cast->m_flags2f8 & 0x40000)) {
            continue;
        }
        mobs[count] = mob;
        ++count;
    }
    if (count) {
        const unsigned int seed = static_cast<unsigned int>(XG::GetTimeBaseCount());
        Eva::EmRandom random(seed);
        CommonTalkMob* mob = mobs[static_cast<int>(random.GetInt() % count)];
        if (mob) {
            Say(mob, situation, 1, -1, unknown);
        }
    }
}

static inline int FindLineIn(int fighter, const char* name) {
    CommonTalkFiles* files = g_1415681b8->m_files900;
    if (files) {
        const Common::Message::MsgData* messages = files->GetCommonMessages(fighter);
        if (messages) {
            return Common::Message::MsgData::FindEntryA(messages, name);
        }
    }
    return -1;
}

void QuestCommonTalk::SayLine(int chara, int costume, int index, int face, int busy,
                              int situation, int unknown30, int unknown28, int unknown50,
                              int repeat) {
    int number;
    bool known = false;
    for (number = 0; number < kFighterCount; ++number) {
        if (m_fighters08[number].speaker.Fits(chara, costume)) {
            known = true;
            break;
        }
    }
    if (known) {
        if (!repeat && m_fighters08[number].said[situation]) {
            return;
        }
        m_speaker20d8 = m_fighters08[number].speaker;
        m_fighter20e4 = number;
        m_situation20e8 = situation;
        if (!repeat && situation != 13) {
            m_fighters08[number].said[situation] = 1;
        }
    }
    if (!repeat) {
        for (std::vector<Line>::iterator it = m_own2108.begin(); it != m_own2108.end(); ++it) {
            if (it->chara == chara &&
                (it->costume < 0 || costume < 0 || it->costume == costume) &&
                it->situation == situation) {
                if (it->line >= 0) {
                    sub_140819930(0xc, it->line, it->talk, -1, 0, -1, 1, -1, -1, -1, 0);
                }
                return;
            }
        }
    }

    CommonTalkFiles* files = g_1415681b8->m_files900;
    CommonTalkFile* file = !files ? nullptr : files->GetCommonTalk();
    CommonTalkGroup* found = nullptr;
    std::vector<CommonTalkRemark*> remarks(30);
    int chara_index = -1;
    int situation_index = -1;
    if (file) {
        int chara_count = file->m_count08;
        for (int i = 0; i < chara_count; ++i) {
            if (file->GetChara(i)->kind == chara) {
                CommonTalkGroup* group = file->GetChara(i);
                chara_index = i;
                if (group) {
                    int situation_count = group->count;
                    for (int j = 0; j < situation_count; ++j) {
                        if (sub_140814fd0(file->GetSituation(i, j)->kind) == situation) {
                            found = file->GetSituation(i, j);
                            situation_index = j;
                            break;
                        }
                    }
                }
                break;
            }
        }
        remarks.clear();
        if (found) {
            int count = found->count;
            for (int i = 0; i < count; ++i) {
                CommonTalkRemark* remark = file->GetRemark(chara_index, situation_index, i);
                if (!remark) {
                    continue;
                }
                if (remark->costume < 0 && sub_140818610(chara, costume)) {
                    continue;
                }
                if (remark->chara != chara) {
                    continue;
                }
                if (remark->costume >= 0 && remark->costume != costume) {
                    continue;
                }
                if (sub_140815300(remark->face) != face) {
                    continue;
                }
                if (sub_140814fd0(remark->situation) != situation) {
                    continue;
                }
                if (remark->condition && !sub_1407ba130(remark->condition, index)) {
                    continue;
                }
                remarks.push_back(remark);
            }
        }
        if (!remarks.empty()) {
            int count = static_cast<int>(remarks.size());
            const unsigned int seed = static_cast<unsigned int>(XG::GetTimeBaseCount());
            Eva::EmRandom random(seed);
            CommonTalkRemark* remark = remarks[static_cast<int>(random.GetInt() % count)];
            if (remark) {
                for (int i = 0; i < 5; ++i) {
                    int fighter = m_fighter20e4;
                    const char* name = file->GetName(remark->names[i]);
                    int line = -1;
                    if (name && *name) {
                        line = FindLineIn(fighter, name);
                    }
                    if (line >= 0) {
                        sub_140183ff0("QuestCommonTalk:[%d]%s", line, file->GetName(remark->names[i]));
                        m_lines20f0.push_back(line);
                        if (!busy) {
                            sub_140819930(m_fighter20e4 + 0x1a, line, situation, m_speaker20d8.chara,
                                          0, unknown28, unknown30, costume, face, index, unknown50);
                        }
                    }
                }
            }
        }
    }
}

void QuestCommonTalk::Say(CommonTalkMob* mob, int situation, int unknown30, int unknown28,
                          int unknown50) {
    CommonTalkCast* cast = sub_1408147f0(mob);
    if (!cast) {
        return;
    }
    int busy = 0;
    int repeat = 0;
    if ((cast->m_flags2fc & 0x1000000) && situation == 15) {
        repeat = 1;
    }
    if ((cast->m_flags2f8 & 0x80000) || (cast->m_flags304 & 0x40)) {
        busy = 1;
    }
    int face = !cast->IsActionDone() ? cast->m_face368 : cast->m_formFace3f4;
    int costume = cast->m_spec40.GetCostume();
    int chara = cast->m_spec40.GetChara();
    int index = cast->GetPlayerIndex();
    SayLine(chara, costume, index, face, busy, situation, unknown30, unknown28, unknown50, repeat);
}

void QuestCommonTalk::InitMembers() {
    CommonTalkBattle* battle = g_1415681c0;
    for (int i = 0; i < kMemberCount; ++i) {
        m_members2120[i].Clear();
        CommonTalkMob* mob = battle->GetMob(i);
        if (mob) {
            m_members2120[i].index = mob->m_event2300;
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
