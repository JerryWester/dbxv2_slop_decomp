#include "XG/Heap.h"
#include "Game/Quest/QuestBattleTalk.h"
#include "Eva/EmDrawContext.h"
#include "Job/Functor.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Common/CharaImage.h"
#include "Game/Common/CharaNames.h"
#include "Game/Common/Message/File.h"
#include "Game/Menu/Talk.h"
#include "Game/Quest/QuestTalkFile.h"
#include "Game/Quest/QuestVoice.h"
#include "XG/Monitor.h"
#include <cstdlib>
#include <cstring>

namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);  // 0x140158980
}

namespace XG {
namespace Game {
namespace Quest {
class TalkCast;
}
}
}

XG::Game::Quest::TalkCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {

class RenderOverlayMgr {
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
    virtual void BeginOverlay(const GE::DeviceWin32Dx11* dev);  // [36] +0x120
    virtual void EndOverlay(const GE::DeviceWin32Dx11* dev);    // [37] +0x128
};

extern "C" RenderOverlayMgr* sub_140790710();
extern "C" void sub_1407be9a0(BattleTalkPanel* panel, Eva::EmDrawContext* ctx);

// GUESS: names; implementations external.
extern void* g_141568168;                    // job manager
extern unsigned char* g_1415681b8;           // battle system
Job::QueuePrefix* sub_1402c8c40(void* manager, int index);
void sub_140801350(void* object, int first, int second, int third, int fourth);
int sub_14081afb0(void* object, int id);
void sub_140183ff0(const char* format, ...);  // debug print

namespace {

// Views of other quest and battle types, only what this file uses.
struct TalkCharaInfo {
    unsigned char m_unknown00[0xa8];
    int m_translate_a8;
    std::string m_name_b0;
};

class TalkCastSpec {
public:
    int GetChara();                 // 0x1400431a0 (folded)
    int GetCostume();               // 0x1400433d0 (folded)
    int GetCharaInfoId();           // 0x140046ee0 (folded)
    TalkCharaInfo* GetCharaInfo();  // 0x1407e6100
};

}  // namespace

class TalkCast {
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
    virtual void vf84(); virtual void vf85(); virtual void vf86(); virtual void vf87();
    virtual void vf88(); virtual void vf89(); virtual void vf90(); virtual void vf91();
    virtual void vf92(); virtual void vf93();
    virtual int HasMaster();        // [94] +0x2f0
    TalkCast* GetMaster();          // 0x1407de3e0
    int GetPlayerIndex();           // 0x1407de420

    unsigned char m_unknown08[0x38];
    TalkCastSpec m_spec40;
    unsigned char m_unknown41[0x2fc - 0x41];
    unsigned int m_flags2fc;
    unsigned char m_unknown300[0x68];
    int m_face368;
    unsigned char m_unknown36c[0x84];
    int m_nextFace3f0;              // used once
    int m_formFace3f4;
};

class TalkCastList {
public:
    TalkCast* GetCast(int index);   // 0x1407e2e30
    int GetCount();                 // 0x1407e2eb0
    TalkCast* GetNpc();             // 0x1407e32f0
};

class TalkFiles {
public:
    const QuestTalkFile* GetTalkFile();                            // 0x1407fd620
    const Common::Message::MsgData* GetMessages(int slot);         // 0x140800870
    int FindVoiceSheet(const char* code);                          // 0x1407fd420
};

struct TalkMob {
    unsigned char m_unknown00[0x44];
    int m_slot44;
    unsigned char m_unknown48[0x74];
    int m_chara_bc;
    int m_costume_c0;
    int GetFormKind();              // 0x1400c8bb0
};

struct TalkQuest {
    unsigned char m_unknown000[0xa0];
    int m_category0a0;
    unsigned char m_unknown0a4[0x85c];
    TalkFiles* m_files900;
    unsigned char m_unknown908[0x10];
    void* m_events918;
    unsigned char m_unknown920[0x28];
    QuestVoice* m_voice948;
    unsigned char m_unknown950[0x10];
    TalkCastList* m_casts960;
    int GetCategory() const { return m_category0a0 >= 0x13 ? 0x12 : m_category0a0; }
};

struct TalkBattle {
    unsigned char m_unknown0000[0x3a58];
    TalkMob* m_mobs3a58[14];
    unsigned char m_unknown3ac8[0xfe8];
    Common::CharaImage* m_images4ab0;
    int IsLoaded(int slot);         // 0x140169cf0
    TalkMob* GetMob(int index) { return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr; }
};

class TalkNames {
public:
    const wchar_t* Find(const wchar_t* key);  // 0x1406786f0
};

extern TalkBattle* g_1415681c0;
extern void* g_1415681d0;
extern const char* g_1414c1930[15];
TalkNames* sub_140668cb0(void* service);
TalkCast* sub_1408158c0();          // the cast member of the player
int sub_1408150d0(int face);
int sub_140816010();
int GetPlayerCount();

inline TalkQuest* GetTalkQuest() { return reinterpret_cast<TalkQuest*>(g_1415681b8); }

inline void QuestBattleTalk::vf04() {
    Common::OggyBase::vf04();
    if (m_panel) {
        delete m_panel;
        m_panel = nullptr;
    }
    Job::HandlePrefix* job = m_job1f0;
    if (job) {
        job->Detach();
        m_list08.remove(job);
        m_job1f0 = nullptr;
    }
    m_vec248.clear();
    m_vec260.clear();
    m_vec278.clear();
}

// noinline: the deleting destructor calls it, while other bodies of this file
// expand functions that also stand alone.
__declspec(noinline) QuestBattleTalk::~QuestBattleTalk() {
    QuestBattleTalk::vf04();
}

void QuestBattleTalk::vf11(Eva::EmDrawContext* ctx) {
    Menu::OggyBase::vf11(ctx);
    sub_140790710()->BeginOverlay(ctx->GetGeDevice());
    sub_1407be9a0(m_panel, ctx);
    sub_140790710()->EndOverlay(ctx->GetGeDevice());
}

void QuestBattleTalk::vf02(Job::HandlePrefix* job) {
    Common::OggyBase* target = static_cast<Common::OggyBase*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context =
        Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(m_priority290);
    device->ApplyPriority();
    target->vf11(context);
    device->PopPriority();
}

inline void QuestBattleTalk::vf03() {
    Common::OggyBase::vf03();
    m_vec248.clear();
    m_vec260.clear();
    m_vec278.clear();
    m_panel = XG_NEW BattleTalkPanel();
    m_panel->Reset();
    sub_1402c75d0(2);
    // The draw callback is the virtual vf02 (through a vcall thunk); Functor's
    // callback type names the job parameter as a HandlePrefix*.
    Job::Functor<QuestBattleTalk>::Callback callback =
        reinterpret_cast<Job::Functor<QuestBattleTalk>::Callback>(&QuestBattleTalk::vf02);
    Job::QueuePrefix* queue = sub_1402c8c40(g_141568168, 0x17);
    Job::IFunctor* functor = XG_NEW Job::Functor<QuestBattleTalk>(this, callback);
    void* job = queue->Submit(functor, this);
    if (job) m_list08.push_back(job);
    m_job1f0 = static_cast<Job::HandlePrefix*>(job);
    m_npc234 = -1;
    m_npcValue238 = -1;
    m_cast228 = -1;
}

QuestBattleTalk::QuestBattleTalk()
    : OggyBaseSe(2, 10), m_talk1f8(0), m_choice1fc(0), m_entry200(1), m_state204(-1), m_state208(-1),
      m_panel(nullptr), m_flags218(0), m_choiceStep21c(0), m_hasVoice220(0), m_voiceSheet224(-1), m_cast228(-1),
      m_talkId22c(-1), m_choiceId230(-1), m_npc234(-1), m_npcValue238(-1), m_stockLine23c(-1), m_timer240(0),
      m_priority290(0x6f), m_monitor(0) {
    m_job1f0 = nullptr;
    QuestBattleTalk::vf03();
}

void QuestBattleTalk::vf09(float elapsed) {
    if (!m_panel->IsReady()) {
        return;
    }
    unsigned char* system = g_1415681b8;
    {
        MonitorLock lock(m_monitor);
        m_panel->Update();
    }
    switch (m_state204) {
    case 2:
        if (m_panel && m_panel->IsFinished()) {
            if (m_flags218 & 2) {
                if (!m_panel->GetResult()) {
                    void* sound = *reinterpret_cast<void**>(g_1415681b8 + 0x918);
                    if (sound) sub_140801350(sound, 0x42, 4, 0, 0);
                }
                m_state208 = m_state204;
                m_state204 = -1;
                m_choiceStep21c = 0;
            } else {
                UpdateChoice();
            }
        }
        break;
    case 3:
        if (m_panel && m_panel->IsFinished()) {
            m_state208 = m_state204;
            m_state204 = -1;
        }
        break;
    case 0:
    case 1:
    case 5:
    case 6: {
        void* talk = *reinterpret_cast<void**>(system + 0x948);
        bool next = false;
        if (m_hasVoice220) {
            if (!talk || sub_14081afb0(talk, m_voiceSheet224)) next = true;
        } else {
            m_timer240 += elapsed;
            if (m_timer240 >= 3.0f) next = true;
        }
        if (next) {
            if (!m_panel || !m_panel->IsFinished()) {
                m_panel->Advance();
                m_timer240 = 0;
                m_hasVoice220 = 0;
            }
        }
        if (m_panel && m_panel->IsFinished()) {
            NextEntry();
        }
        break;
    }
    case 4: {
        void* talk = *reinterpret_cast<void**>(system + 0x948);
        bool next = false;
        if (m_hasVoice220) {
            if (!talk || sub_14081afb0(talk, m_voiceSheet224)) next = true;
        } else {
            m_timer240 += elapsed;
            if (m_timer240 >= 3.0f) next = true;
        }
        if (next) {
            if (!m_panel || !m_panel->IsFinished()) {
                m_panel->Advance();
                m_timer240 = 0;
                m_hasVoice220 = 0;
            }
        }
        if (m_panel && m_panel->IsFinished()) {
            m_vec278.push_back(m_stockLine23c);
            m_state208 = m_state204;
            m_state204 = -1;
        }
        break;
    }
    default:
        if (!m_panel || !m_panel->IsFinished()) {
            sub_140183ff0("TalkEndBug! CallEngineer!");
            Stop(0, 1);
        }
        break;
    }
    Menu::OggyBase::vf09(elapsed);
}

// noinline here and below: retail calls these everywhere, while it expands the
// other functions of this file that also stand alone.
__declspec(noinline) const QuestTalkFile::Talk* QuestTalkFile::GetTalkOfKind(int kind, unsigned int index) const {
    if (index < m_talkCount0c && static_cast<unsigned int>(kind) < kKindCount) {
        unsigned short count;
        if (kind == kNormal) {
            count = m_kindCount10;
        } else if (kind == kChoice) {
            count = m_choiceCount12;
        } else if (kind == kSpecial) {
            count = m_specialCount14;
        } else {
            return nullptr;
        }
        if (index < count) {
            unsigned int offset;
            if (kind == kNormal) {
                offset = m_normal18;
            } else if (kind == kChoice) {
                offset = m_choice1c;
            } else {
                offset = m_special20;
            }
            return reinterpret_cast<const Talk*>(reinterpret_cast<const unsigned char*>(this) +
                                                 index * sizeof(Talk) + offset);
        }
    }
    return nullptr;
}

const QuestTalkFile::Entry* QuestTalkFile::GetEntry(unsigned int index, unsigned int entry) const {
    const Talk* talk = GetTalk(index);
    if (talk && entry <= talk->m_entryCount08) {
        return GetEntries() + (talk->m_firstEntry04 + entry);
    }
    return nullptr;
}

__declspec(noinline) const QuestTalkFile::Entry* QuestTalkFile::GetEntryOfKind(
    int kind, unsigned int index, unsigned int entry) const {
    const Talk* talk = GetTalkOfKind(kind, index);
    if (!talk || entry > talk->m_entryCount08) {
        return nullptr;
    }
    return GetEntries() + (talk->m_firstEntry04 + entry);
}

// Slots of the quest files: names of the messages, then the names of the cues.
inline const Common::Message::MsgData* QuestBattleTalk::GetMessages(int table) {
    TalkFiles* files = GetTalkQuest()->m_files900;
    if (files) {
        if (table == 0xc) {
            return files->GetMessages(0xc);
        } else if (table == 0xf) {
            return files->GetMessages(0xf);
        } else if (table == 0x17) {
            return files->GetMessages(0x17);
        } else if (static_cast<unsigned int>(table - 0x1a) <= 100) {
            return files->GetMessages(table);
        }
    }
    return nullptr;
}

inline const Common::Message::MsgData* QuestBattleTalk::GetCueNames(int table) {
    TalkFiles* files = GetTalkQuest()->m_files900;
    if (files) {
        int slot;
        if (table == 0xc) {
            slot = 0xd;
        } else if (table == 0xf) {
            slot = 0x10;
        } else if (table == 0x17) {
            slot = 0x18;
        } else if (static_cast<unsigned int>(table - 0x1a) <= 100) {
            slot = table + 0x65;
        } else {
            return nullptr;
        }
        return files->GetMessages(slot);
    }
    return nullptr;
}

const QuestTalkFile* QuestBattleTalk::GetTalkFile() {
    TalkFiles* files = GetTalkQuest()->m_files900;
    return files ? files->GetTalkFile() : nullptr;
}

int QuestBattleTalk::GetSelected() {
    Menu::Talk* talk = m_panel ? m_panel->GetTalk() : nullptr;
    return talk ? talk->GetSelected() : -1;
}

__declspec(noinline) int QuestBattleTalk::GetChoiceCount(int choice) {
    const QuestTalkFile* file = GetTalkFile();
    const QuestTalkFile::Talk* talk = file ? file->GetChoice(choice) : nullptr;
    if (talk && talk->m_entryCount08 > 1) {
        return 2;
    }
    return -1;
}

inline int QuestBattleTalk::FindLineIn(int table, const char* name) {
    const Common::Message::MsgData* messages = GetMessages(table);
    if (messages) {
        return Common::Message::MsgData::FindEntryA(messages, name);
    }
    return -1;
}

int QuestBattleTalk::FindLine(const char* name) {
    int line = -1;
    if (name && *name) {
        line = FindLineIn(0xc, name);
    }
    return line;
}

const char* QuestBattleTalk::GetCueName(int table, const char* name) {
    if (!name) {
        return nullptr;
    }
    TalkFiles* files = GetTalkQuest()->m_files900;
    if (!files) {
        return nullptr;
    }
    if (table == 0xc) {
        table = 0xd;
    } else if (table == 0xf) {
        table = 0x10;
    } else if (table == 0x17) {
        table = 0x18;
    } else if (static_cast<unsigned int>(table - 0x1a) <= 100) {
        table += 0x65;
    } else {
        return nullptr;
    }
    const Common::Message::MsgData* cues = files->GetMessages(table);
    if (!cues) {
        return nullptr;
    }
    const char* cue = Common::Message::MsgData::GetTextA(cues, name, 0);
    if (strcmp(cue, "") == 0) {
        cue = name;
    }
    return cue;
}

int QuestBattleTalk::IsFree() {
    return m_panel ? m_panel->IsFinished() : 0;
}

int QuestBattleTalk::IsChoiceMade(int talk) {
    for (std::vector<FinishedChoice>::iterator it = m_vec260.begin(); it != m_vec260.end(); ++it) {
        if (it->talk == talk) {
            return 1;
        }
    }
    return 0;
}

int QuestBattleTalk::IsTalkFinished(int talk) {
    for (std::vector<int>::iterator it = m_vec248.begin(); it != m_vec248.end(); ++it) {
        if (*it == talk) {
            return 1;
        }
    }
    return 0;
}

int QuestBattleTalk::IsStockLineFinished(int line) {
    for (std::vector<int>::iterator it = m_vec278.begin(); it != m_vec278.end(); ++it) {
        if (*it == line) {
            return 1;
        }
    }
    return 0;
}

int QuestBattleTalk::IsShowing(int state) {
    if (!IsFree() && m_state204 == state) {
        return 1;
    }
    return 0;
}

void QuestBattleTalk::AddFinishedTalk(int talk) {
    m_vec248.push_back(talk);
}

void QuestBattleTalk::sub_1407b67b0() {
    if (m_panel) {
        m_panel->sub_1407bed40();
    }
}

void QuestBattleTalk::SetVisible(int visible) {
    if (m_panel) {
        m_panel->SetVisible(visible);
    }
}

void QuestBattleTalk::SetChoiceText(int index, int table, int line, int page) {
    const Common::Message::MsgData* messages = GetMessages(table);
    if (messages && m_panel && line >= 0) {
        const void* text = Common::Message::MsgData::GetText(messages, line, page);
        if (text) {
            m_panel->SetChoiceText(index, text);
        }
    }
}

// The cue "CCBF_GNL..." names its voice sheet with its last three letters.
int QuestBattleTalk::FindVoiceSheet(std::string cue) {
    TalkFiles* files = GetTalkQuest()->m_files900;
    if (!files) {
        return -1;
    }
    QuestVoice* voice = GetTalkQuest()->m_voice948;
    if (!voice) {
        return -1;
    }
    std::string prefix = cue.substr(0, 8);
    if (prefix.compare("CCBF_GNL") == 0) {
        std::string code = cue.substr(cue.size() - 3);
        int sheet = files->FindVoiceSheet(code.c_str());
        if (sheet < 0) {
            return -1;
        }
        if (voice->QueryOwner(sheet, const_cast<char*>(cue.c_str())) >= 0) {
            return sheet;
        }
        return -1;
    }
    return -1;
}

void QuestBattleTalk::GetLookOfFighter(int speaker, int* costume, int* face, int fixed) {
    if (speaker < 0) {
        return;
    }
    int new_costume = GetTalkQuest()->GetCategory() == 0 && fixed ? -1 : *costume;
    int new_face = -1;
    int i = sub_140816010();
    TalkBattle* battle = g_1415681c0;
    for (; i < GetPlayerCount(); ++i) {
        TalkMob* mob = battle->GetMob(i);
        if (mob && battle->IsLoaded(mob->m_slot44) && speaker == mob->m_chara_bc) {
            new_costume = GetTalkQuest()->GetCategory() == 0 && fixed ? -1 : mob->m_costume_c0;
            new_face = mob->GetFormKind();
            break;
        }
    }
    if (*costume < 0) {
        *costume = new_costume;
    }
    if (*face < 0 && !fixed) {
        *face = new_face;
    }
}

void QuestBattleTalk::GetLookOfCast(int cast, int speaker, int* costume, int* face, int fixed) {
    TalkCast* member = QmlIdToEventCast(cast);
    if (member && (member->m_flags2fc & 0x40) && member->m_spec40.GetChara() == speaker) {
        if (*face < 0) {
            *face = member->m_face368;
            if (member->m_nextFace3f0 >= 0) {
                *face = member->m_nextFace3f0;
                member->m_nextFace3f0 = -1;
            }
        }
        if (*costume < 0) {
            *costume = member->m_spec40.GetCostume();
            member->m_spec40.GetChara();
            *costume = GetTalkQuest()->GetCategory() == 0 && fixed ? -1 : *costume;
        }
    }
}

void QuestBattleTalk::PlayVoice(int table, int line, int notify) {
    const Common::Message::MsgData* messages = GetMessages(table);
    if (!messages) {
        return;
    }
    m_hasVoice220 = 0;
    if (!Common::Message::MsgData::GetName(messages, line)) {
        return;
    }
    m_voiceSheet224 = 0x142;
    if (table == 0xf) {
        m_voiceSheet224 = 0x144;
    } else if (static_cast<unsigned int>(table - 0x1a) <= 100) {
        m_voiceSheet224 = table + 0x14e;
    } else if (table == 0x17) {
        m_voiceSheet224 = 0x147;
    }
    const Common::Message::MsgData* cues = GetCueNames(table);
    if (!cues) {
        return;
    }
    const char* cue = static_cast<const char*>(Common::Message::MsgData::GetText(cues, line, 0));
    if (strcmp(cue, "") == 0) {
        cue = static_cast<const char*>(Common::Message::MsgData::GetName(cues, line));
    }
    if (!cue || strcmp(cue, "") == 0) {
        return;
    }
    QuestVoice* voice = GetTalkQuest()->m_voice948;
    if (voice) {
        if (GetTalkQuest()->GetCategory() == 0x12) {
            int sheet = FindVoiceSheet(cue);
            if (sheet >= 0) {
                m_voiceSheet224 = sheet;
            }
        }
        m_hasVoice220 = voice->PlayNamed(m_voiceSheet224, const_cast<char*>(cue), notify);
    }
}

__declspec(noinline) void QuestBattleTalk::Stop(int advance, int stop_voice) {
    m_panel->Close();
    if (m_state204 != -1) {
        if (m_state204 == 4) {
            m_vec278.push_back(m_stockLine23c);
        }
        m_state208 = m_state204;
        m_state204 = -1;
    }
    if (m_talkId22c >= 0) {
        m_vec248.push_back(m_talkId22c);
    }
    if (advance && GetChoiceCount(m_choice1fc) > 0) {
        const QuestTalkFile* file = GetTalkFile();
        if (file) {
            const QuestTalkFile::Entry* entry =
                file->GetEntryOfKind(QuestTalkFile::kChoice, m_choice1fc, 1);
            if (entry) {
                m_choice1fc = entry->m_otherTalk02;
            }
        }
    }
    QuestVoice* voice = GetTalkQuest()->m_voice948;
    if (voice && stop_voice) {
        voice->StopAll();
    }
    m_cast228 = -1;
    m_entry200 = 1;
}

void QuestBattleTalk::NextEntry() {
    if (m_talk1f8 >= 0) {
        const QuestTalkFile* file = GetTalkFile();
        const QuestTalkFile::Talk* talk = file ? file->GetTalk(m_talk1f8) : nullptr;
        if (file) {
            const QuestTalkFile::Entry* first = file->GetEntry(m_talk1f8, 0);
            if (talk && first && talk->m_entryCount08 && m_entry200 < talk->m_entryCount08) {
                const char* name = file->GetTextName(file->GetEntry(m_talk1f8, m_entry200));
                if (name && *name) {
                    const QuestTalkFile::Entry* entry = file->GetEntry(m_talk1f8, m_entry200);
                    if (entry) {
                        int costume = entry->m_costume0c;
                        int face = entry->m_face0e;
                        int speaker = entry->m_speaker0a;
                        int line = FindLine(name);
                        m_state208 = m_state204;
                        m_state204 = entry->m_state08;
                        if (m_cast228 >= 0) {
                            GetLookOfCast(m_cast228, speaker, &costume, &face, m_state204 == 1);
                        } else {
                            GetLookOfFighter(speaker, &costume, &face, m_state204 == 1);
                        }
                        if (line >= 0) {
                            Start(0xc, m_talkId22c, m_state204, line, speaker, costume, face,
                                  m_cast228, 0, m_entry200);
                        }
                    }
                    ++m_entry200;
                    return;
                }
            }
        }
    }
    m_entry200 = 1;
    Stop(0, 1);
}

void QuestBattleTalk::Start(int table, int talk, int state, int line, int speaker, int costume,
                            int face, int cast, int value, int entry) {
    m_flags218 = 0;
    if (!m_job1f0) {
        vf03();
    }
    if (!IsFree()) {
        Stop(0, 1);
    }
    m_cast228 = cast;
    if (table == 0xc) {
        m_talkId22c = talk;
        m_talk1f8 = talk;
        const QuestTalkFile* file = GetTalkFile();
        const QuestTalkFile::Entry* message = file ? file->GetEntry(talk, entry) : nullptr;
        if (file && message) {
            const char* name = file->GetTextName(message);
            if (line < 0) {
                line = FindLine(name);
            }
            if (speaker < 0) {
                speaker = message->m_speaker0a;
            }
            if (message->m_costume0c >= 0) {
                costume = message->m_costume0c;
            }
            if (message->m_face0e >= 0) {
                face = message->m_face0e;
            }
            if (state == -1) {
                state = message->m_state08;
            }
            if (line >= 0) {
                if (m_cast228 >= 0) {
                    GetLookOfCast(m_cast228, speaker, &costume, &face, state == 1);
                } else {
                    GetLookOfFighter(speaker, &costume, &face, state == 1);
                }
                m_state208 = m_state204;
                m_state204 = state;
                Show(0xc, line, 0, state, speaker, costume, face, m_cast228);
            }
        }
    } else if (static_cast<unsigned int>(table - 0x1a) <= 100) {
        if (m_cast228 >= 0) {
            GetLookOfCast(m_cast228, speaker, &costume, &face, 0);
            TalkCast* member = QmlIdToEventCast(m_cast228);
            if (member) {
                face = member->m_formFace3f4 >= 0 ? member->m_formFace3f4 : member->m_face368;
            }
        }
        m_state208 = m_state204;
        m_state204 = 0;
        Show(table, line, 0, 0, speaker, costume, face, m_cast228);
        if (value) {
            TalkCast* member = QmlIdToEventCast(m_cast228);
            if (member) {
                member->vf37();
            }
        }
        m_talkId22c = -1;
        m_talk1f8 = -1;
    } else {
        if (m_cast228 >= 0) {
            GetLookOfCast(m_cast228, speaker, &costume, &face, 0);
            TalkCast* member = QmlIdToEventCast(m_cast228);
            if (member) {
                face = member->m_formFace3f4 >= 0 ? member->m_formFace3f4 : member->m_face368;
            }
        }
        m_state208 = m_state204;
        m_state204 = 0;
        Show(table, line, 0, 0, speaker, costume, face, m_cast228);
        m_talk1f8 = -1;
        m_talkId22c = -1;
    }
    m_timer240 = 0;
}

void QuestBattleTalk::StartNpcTalk(int talk, int line, int cast, int value) {
    if (talk < 0 && line < 0) {
        return;
    }
    if (!IsFree()) {
        Stop(0, 1);
    }
    m_flags218 = 0;
    m_choiceStep21c = 0;
    m_state208 = m_state204;
    m_state204 = 2;
    if (cast >= 0) {
        m_npc234 = cast;
    }
    m_npcValue238 = value;
    int costume = 0;
    int choices = 0;
    TalkCast* member = QmlIdToEventCast(cast);
    if (member) {
        costume = member->m_spec40.GetCostume();
        if (IsAvatar(member->m_spec40.GetChara())) {
            m_flags218 |= 4;
        }
    }
    if (line < 0) {
        m_choice1fc = talk;
    }
    const QuestTalkFile* file = GetTalkFile();
    const QuestTalkFile::Entry* entry = file ? file->GetChoiceEntry(m_choice1fc) : nullptr;
    if (file && entry) {
        const char* name = file->GetTextName(file->GetChoiceEntry(m_choice1fc));
        int speaker = entry->m_speaker0a;
        if (entry->m_costume0c >= 0) {
            costume = entry->m_costume0c;
        }
        int message = line < 0 ? FindLine(name) : line;
        if (line < 0) {
            choices = GetChoiceCount(m_choice1fc);
        }
        Show(0xc, message, choices, 2, speaker, costume, -1, cast);
    }
}

void QuestBattleTalk::StartGreeting(int cast) {
    if (!IsFree()) {
        Stop(0, 1);
    }
    m_state208 = m_state204;
    m_state204 = 2;
    m_flags218 = 2;
    Show(0xc, FindLineIn(0xc, "AVB_N0"), 2, 2, 0x42, 0, -1, cast);
}

void QuestBattleTalk::UpdateChoice() {
    switch (m_choiceStep21c) {
    case 0: {
        m_choiceId230 = m_choice1fc;
        const QuestTalkFile* file = GetTalkFile();
        const QuestTalkFile::Talk* talk = file ? file->GetChoice(m_choice1fc) : nullptr;
        const QuestTalkFile::Entry* entry = file ? file->GetChoiceEntry(m_choice1fc) : nullptr;
        if (file && talk && entry) {
            if (GetChoiceCount(m_choice1fc) <= 0) {
                if (talk->m_event0c == 2) {
                    void* events = GetTalkQuest()->m_events918;
                    if (events) {
                        sub_140801350(events, entry->m_speaker0a, 2, talk->m_value10,
                                      talk->m_value14);
                    }
                }
                m_choiceStep21c = 2;
            } else {
                int result = m_panel->GetResult();
                if (result == 0) {
                    void* events = GetTalkQuest()->m_events918;
                    if (events) {
                        sub_140801350(events, entry->m_speaker0a, talk->m_event0c,
                                      talk->m_value10, talk->m_value14);
                    }
                }
                const QuestTalkFile::Entry* answer =
                    file->GetEntryOfKind(QuestTalkFile::kChoice, m_choice1fc, result + 1);
                int line = -1;
                if (answer) {
                    line = FindLine(file->GetTextName(answer));
                    m_choice1fc = answer->m_nextTalk04;
                }
                StartNpcTalk(-1, line, -1, -1);
                m_choiceStep21c = 1;
            }
        }
        break;
    }
    case 2: {
        const QuestTalkFile* file = GetTalkFile();
        if (file) {
            const QuestTalkFile::Entry* entry =
                file->GetEntryOfKind(QuestTalkFile::kChoice, m_choice1fc, 1);
            if (entry) {
                m_choice1fc = entry->m_nextTalk04;
            }
        }
    }
    // fall through
    case 1:
        m_state208 = m_state204;
        m_state204 = -1;
        m_choiceStep21c = 0;
        if (m_choiceId230 >= 0) {
            FinishedChoice finished;
            finished.talk = m_choiceId230;
            finished.value = m_npcValue238;
            m_vec260.push_back(finished);
            m_choiceId230 = -1;
        }
        break;
    }
}

void QuestBattleTalk::Show(int table, int line, int choices, int state, int speaker, int costume,
                           int face, int cast) {
    TalkBattle* battle = g_1415681c0;
    if (!IsFree()) {
        Stop(0, 1);
    }
    const Common::Message::MsgData* messages = GetMessages(table);
    if (!messages) {
        return;
    }
    Common::CharaImage* images = battle->m_images4ab0;
    if (!images) {
        return;
    }
    int is_member = 0;
    TalkCast* player = sub_1408158c0();
    TalkCast* master;
    if (player && player->HasMaster() && (master = player->GetMaster()) != nullptr &&
        master->m_spec40.GetChara() == speaker) {
        speaker = player->m_spec40.GetChara();
        costume = player->m_spec40.GetCostume();
        face = player->m_face368;
        cast = player->GetPlayerIndex();
        if (IsAvatar(speaker)) {
            speaker = 100;
        }
    } else {
        TalkCast* member = QmlIdToEventCast(cast);
        if (member && member->HasMaster() && (master = member->GetMaster()) != nullptr) {
            TalkCast* other = nullptr;
            if (master->m_spec40.GetChara() == speaker) {
                other = member;
            } else if (member->m_spec40.GetChara() == speaker) {
                other = master;
            }
            if (other) {
                speaker = other->m_spec40.GetChara();
                costume = other->m_spec40.GetCostume();
                face = other->m_face368;
                cast = other->GetPlayerIndex();
                is_member = 1;
            }
        }
    }
    int form = sub_1408150d0(face);
    if (form == 0xf && Battle::MobStateUtil::IsLargeModel(speaker)) {
        form = 0x13;
    }
    int image = images->GetImage(speaker, costume, form, 0);
    int shown_state = state != -1 ? state : 0;
    PlayVoice(table, line, shown_state == 1);
    std::wstring name(L"");
    if (m_flags218 & 6) {
        TalkQuest* quest = GetTalkQuest();
        TalkCastList* casts = quest->m_casts960;
        if (casts && cast >= 0 && cast < casts->GetCount()) {
            TalkCast* member = quest->m_casts960->GetCast(cast);
            if (member && member->m_spec40.GetCharaInfoId() >= 0) {
                TalkCharaInfo* info = member->m_spec40.GetCharaInfo();
                if (info && info->m_name_b0.size() != 0) {
                    std::string key(info->m_name_b0);
                    wchar_t text[0x40];
                    mbstowcs(text, key.c_str(), 0x40);
                    name = info->m_translate_a8 ? sub_140668cb0(g_1415681d0)->Find(text) : text;
                }
            }
        }
    }
    m_panel->Open(messages, line, choices, shown_state, speaker, costume, image, name.c_str(),
                  is_member ? cast : -1);
}

void QuestBattleTalk::StartStockLine(int line) {
    std::string name("");
    TalkQuest* quest = GetTalkQuest();
    if (!quest || !quest->m_casts960) {
        return;
    }
    TalkCast* npc = quest->m_casts960->GetNpc();
    if (!npc) {
        return;
    }
    int speaker = npc->m_spec40.GetChara();
    int costume = npc->m_spec40.GetCostume();
    int face = npc->m_face368;
    int index = npc->GetPlayerIndex();
    if (speaker < 0) {
        return;
    }
    const char* code = GetCharacterCode(speaker);
    if (static_cast<unsigned int>(line) <= 14) {
        const char* number = g_1414c1930[line];
        name = "";
        name += "CAT_";
        name += code;
        name += "_";
        name += number;
    }
    const char* text = name.c_str();
    int message = -1;
    if (text && *text) {
        message = FindLineIn(0x17, text);
    }
    if (message < 0) {
        return;
    }
    if (!IsFree()) {
        Stop(0, 1);
    }
    m_flags218 = 0;
    m_state208 = m_state204;
    m_state204 = 4;
    m_stockLine23c = line;
    PlayVoice(0x17, message, 0);
    Show(0x17, message, -1, 0, speaker, costume, face, index);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
