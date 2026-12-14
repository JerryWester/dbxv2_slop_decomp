// XG::Game::Quest::QuestNpcObject
#include "Game/Quest/QuestNpcObject.h"

#include <string.h>
#include <string>

#include "XG/Heap.h"
#include "Game/Quest/EventMobSpec.h"
#include "Game/Quest/QuestVoice.h"

namespace XG {
namespace Game {
namespace Quest {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.

// A quest cast (the event mob that stands for this NPC in the quest script).
struct QuestNpcCast {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void SetTalking(int talking) = 0;  // [29] +0xe8
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual void vf39() = 0;
    virtual void vf40() = 0;
    virtual void vf41() = 0;
    virtual void vf42() = 0;
    virtual void vf43() = 0;
    virtual void vf44() = 0;
    virtual void vf45() = 0;
    virtual void vf46() = 0;
    virtual void vf47() = 0;
    virtual void vf48() = 0;
    virtual void vf49() = 0;
    virtual void vf50() = 0;
    virtual void vf51() = 0;
    virtual void vf52() = 0;
    virtual void vf53() = 0;
    virtual void vf54() = 0;
    virtual void vf55() = 0;
    virtual void vf56() = 0;
    virtual void vf57() = 0;
    virtual void vf58() = 0;
    virtual void vf59() = 0;
    virtual void vf60() = 0;
    virtual void vf61() = 0;
    virtual void vf62() = 0;
    virtual void vf63() = 0;
    virtual void vf64() = 0;
    virtual void vf65() = 0;
    virtual void vf66() = 0;
    virtual void vf67() = 0;
    virtual void vf68() = 0;
    virtual void vf69() = 0;
    virtual void vf70() = 0;
    virtual void vf71() = 0;
    virtual void vf72() = 0;
    virtual void vf73() = 0;
    virtual void vf74() = 0;
    virtual void vf75() = 0;
    virtual void vf76() = 0;
    virtual void vf77() = 0;
    virtual void vf78() = 0;
    virtual void vf79() = 0;
    virtual void vf80() = 0;
    virtual void vf81() = 0;
    virtual void vf82() = 0;
    virtual void vf83() = 0;
    virtual void vf84() = 0;
    virtual void vf85() = 0;
    virtual void vf86() = 0;
    virtual void vf87() = 0;
    virtual void vf88() = 0;
    virtual void vf89() = 0;
    virtual void vf90() = 0;
    virtual void vf91() = 0;
    virtual void vf92() = 0;
    virtual void vf93() = 0;
    virtual void vf94() = 0;
    virtual int GetValue() = 0;              // [95] +0x2f8
    virtual void vf96() = 0;
    virtual void vf97() = 0;
    virtual void vf98() = 0;
    virtual void vf99() = 0;
    virtual void vf100() = 0;
    virtual void vf101() = 0;
    virtual void vf102() = 0;
    virtual void SetValue(int value) = 0;    // [103] +0x338
    virtual void SetState(int state) = 0;    // [104] +0x340
    virtual void vf105() = 0;
    virtual void vf106() = 0;
    virtual void Notify() = 0;               // [107] +0x358

    int GetTalkValue();                          // sub_1407de420 (+0x2d4)
    int IsIdle();                                // sub_1407ded20
    void ForEachLink(void (QuestNpcCast::*callback)());  // sub_1407e1f30

    unsigned char m_unknown008[0x40 - 0x8];
    EventMobSpec m_spec40;
    unsigned char m_unknown2e8[0x2e8 - 0x40 - sizeof(EventMobSpec)];
    void* m_links2e8;
    unsigned char m_unknown2f0[0x2f8 - 0x2f0];
    unsigned int m_flags2f8;
    unsigned char m_unknown2fc[0x304 - 0x2fc];
    unsigned char m_flags304;
    unsigned char m_unknown305[0x358 - 0x305];
    int m_kind358;
};
QuestNpcCast* QmlIdToEventCast(int id);

struct QuestNpcCastMap {
    int GetCount();                   // sub_1407e2eb0
    QuestNpcCast* GetCast(int index);  // sub_1407e2e30
};

// The quest character a cast plays (EventMobSpec::GetQuestChara).
struct QuestNpcQuestChara {
    unsigned char m_unknown00[0x8];
    int m_index08;
};

struct QuestNpcScriptState {
    unsigned char m_unknown000[0x1fc];
    int m_value1fc;
    int IsDone();                         // sub_1407b64a0
    void Resume(int arg, int resume);     // sub_1407b5800
};
struct QuestNpcScript {
    QuestNpcScriptState* GetState();      // sub_140804860
    void Talk(int cast);                  // sub_140803ec0
    void TalkTo(int value, int cast, int talk);  // sub_140803f70
};
struct QuestNpcSoundEntry {
    short m_unk00;
    short m_sheet02;
    short m_cue04;
};
QuestNpcSoundEntry* sub_140808830(void* table, int id, float* volume, void* state);
int sub_140806580(void* session);

struct QuestNpcQuestSystem {
    QuestNpcCast* FindCast(int id);       // sub_14006a7a0
    __forceinline QuestNpcCast* GetCast(int index) {
        if (m_map960 && index >= 0 && index < m_map960->GetCount()) {
            return m_map960->GetCast(index);
        }
        return nullptr;
    }
    QuestNpcCast* GetCastAt(int index) {
        if (m_map960 == nullptr) {
            return nullptr;
        }
        if (index < 0) {
            return nullptr;
        }
        if (index >= m_map960->GetCount()) {
            return nullptr;
        }
        return m_map960->GetCast(index);
    }

    unsigned char m_unknown000[0x750];
    unsigned char m_sound750[0x928 - 0x750];
    void* m_sounds928;
    void* m_session930;
    unsigned char m_unknown938[0x940 - 0x938];
    QuestNpcScript* m_script940;
    QuestVoice* m_voice948;
    unsigned char m_unknown950[0x960 - 0x950];
    QuestNpcCastMap* m_map960;
};
extern QuestNpcQuestSystem* g_1415681b8;

struct QuestNpcTalkSub {
    void* Func0f260();  // sub_14010f260
    int Func0f490();    // sub_14010f490
};
struct QuestNpcPlayer {
    void StopAction();          // sub_1400d6f60
    void SetMode(int mode);     // sub_1400c4570

    unsigned char m_unknown0000[0x1288];
    int m_state1288;
    unsigned char m_unknown128c[0x15c0 - 0x128c];
    int m_mode15c0;
    unsigned char m_unknown15c4[0x1a70 - 0x15c4];
    Eva::EmVector m_position1a70;
    unsigned char m_unknown1a80[0x1fd0 - 0x1a80];
    QuestNpcTalkSub m_talk1fd0;
};
QuestNpcCast* sub_1408147f0(QuestNpcPlayer* player);
int sub_140120650(int mode);

struct QuestNpcPlayerList {
    int GetLocal();  // sub_140092050
};
struct QuestNpcBattle {
    QuestNpcPlayer* GetPlayer(int index) {
        return static_cast<unsigned int>(index) >= 14 ? nullptr : m_players3a58[index];
    }
    bool IsRunning() { return (m_flags24 & 0x40) && m_pause6f28 == 0; }
    int IsReady() { return (m_flags24 & 0x40) ? m_pause6f28 == 0 : 0; }

    unsigned char m_unknown0000[0x24];
    unsigned char m_flags24;
    unsigned char m_unknown0025[0x7c - 0x25];
    QuestNpcPlayerList m_list7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    QuestNpcPlayer* m_players3a58[14];
    unsigned char m_unknown3ac8[0x6f28 - 0x3ac8];
    int m_pause6f28;
};
extern QuestNpcBattle* g_1415681c0;

// NeQobj (dat_141581a00): the talk request. Its parameters are bytes.
struct QuestNpcQobj {
    void Request(unsigned char kind, unsigned char npc, unsigned char value, unsigned char command);  // 0x14021ffd0
};
extern QuestNpcQobj* g_141581a00;

void sub_14023ee80(int sheet, int cue, int kind, int player);  // GUESS: plays a sound
int IsMobChara(int chara);       // sub_1402900c0
int IsMobVoiceChara(int chara);  // sub_1402900f0
int GetCharaId(const char* code);  // sub_140290000

extern const char* const g_1414c19f0[15];  // mob voice codes (B01 ...)
extern const char* const g_1414c1a70[15];  // mob voice codes (G01 ...)

QuestNpcObject::QuestNpcObject()
    : m_talkPlayer90(-1), m_talkState94(0), m_sound98(0), m_soundKind9c(0), m_castIda0(0),
      m_castIda4(0), m_unkd0(0) {
    memset(m_jobs20, 0, sizeof(m_jobs20));
    m_modelc8 = XG_NEW QuestNpcModel();
    if (m_modelc8) {
        m_modelc8->m_owner70 = reinterpret_cast<QuestNpcModelOwner*>(this);
    }
    SetKind(1);
}

inline void QuestNpcObject::Release() {
    QuestObject::Release();
    if (m_modelc8) {
        delete m_modelc8;
        m_modelc8 = nullptr;
    }
}

inline QuestNpcObject::~QuestNpcObject() {
    Release();
}

inline int QuestNpcObject::IsActive() {
    if (!TestFlags(0x10000000)) {
        return 0;
    }
    QuestNpcBattle* battle = g_1415681c0;
    int active = 0;
    if (battle->m_flags24 & 0x40) {
        active = battle->m_pause6f28 == 0;
    }
    return active;
}

inline int QuestNpcObject::IsShown() {
    if (!TestFlags(0x20000000)) {
        return 0;
    }
    return IsActive();
}

void QuestNpcObject::Draw(Eva::EmDrawContext* ctx) {
    if (IsShown()) {
        if (m_modelc8) {
            m_modelc8->Draw(ctx);
        }
    }
}

void QuestNpcObject::DrawSubScene1(Eva::EmDrawContext* ctx) {
    if (IsShown()) {
        if (m_modelc8) {
            m_modelc8->DrawShadow(ctx);
        }
    }
}

void QuestNpcObject::DrawSubScene7(Eva::EmDrawContext* ctx) {
    if (IsShown()) {
        if (m_modelc8) {
            m_modelc8->DrawSubScene7(ctx);
        }
    }
}

int QuestNpcObject::TestFlags(int flags) {
    return m_flags50 & flags;
}

int QuestNpcObject::GetCastType() {
    QuestNpcCast* cast = QmlIdToEventCast(m_castIda4);
    if (!cast) {
        return -1;
    }
    return cast->m_spec40.GetType();
}

int QuestNpcObject::GetCastValue() {
    if (QuestNpcCast* cast = QmlIdToEventCast(m_castIda0)) {
        return cast->GetValue();
    }
    return -1;
}

void QuestNpcObject::Create() {
    QuestObject::Create();
    if (m_child58) {
        m_child58->m_unk1e8 = 1;
    }
    RegisterUpdateJob(0x14);
    RegisterDrawJob(0x17);
    RegisterSubScene21Job(0x17);
    RegisterSubScene1Job(0x17);
    RegisterSubScene7Job(0x17);
    SetFlags(0x10000000, 1);
    if (m_modelc8) {
        m_modelc8->CreateBody();
        Eva::EmVector rotation = m_modelc8->m_rotation60;
        m_modelc8->TurnTo(rotation);
    }
}

int QuestNpcObject::vf08() {
    if (!m_modelc8) {
        return 1;
    }
    return m_modelc8->IsLoaded();
}

int QuestNpcObject::IsVisible() {
    return IsShown();
}

void QuestNpcObject::PlayVoice() {
    std::string code("");
    std::string voice("CAQR_");
    if (!m_modelc8) {
        return;
    }
    if (IsMobChara(m_modelc8->m_chara18)) {
        QuestNpcQuestSystem* quest = g_1415681b8;
        QuestNpcCast* cast = quest->GetCast(m_castIda0);
        if (cast) {
            QuestNpcQuestChara* chara = static_cast<QuestNpcQuestChara*>(cast->m_spec40.GetQuestChara());
            if (!chara) {
                code.assign("G01", 3);
            } else {
                voice.assign("BDQR_", 5);
                if (IsMobVoiceChara(m_modelc8->m_chara18)) {
                    code.assign("M01", 3);
                    int index = chara->m_index08;
                    if (index >= 0 && static_cast<unsigned int>(index) < 15) {
                        code = g_1414c19f0[index];
                        if (chara->m_index08 >= 10) {
                            voice.assign("CAQR_", 5);
                        }
                    }
                } else {
                    code.assign("G01", 3);
                    int index = chara->m_index08;
                    if (index >= 0 && static_cast<unsigned int>(index) < 15) {
                        code = g_1414c1a70[index];
                        if (chara->m_index08 >= 10) {
                            voice.assign("CAQR_", 5);
                        }
                    }
                }
            }
        }
    } else {
        int chara = m_modelc8->m_chara18;
        int costume = m_modelc8->m_costume1c;
        int goku = GetCharaId("GOK");
        int gohan = GetCharaId("GNY");
        if (chara == goku) {
            if (costume == 14) {
                code = GetCharacterCode(gohan);
            } else {
                code = GetCharacterCode(m_modelc8->m_chara18);
            }
        } else if (chara == gohan) {
            if (costume == 2) {
                code = GetCharacterCode(goku);
            } else {
                code = GetCharacterCode(m_modelc8->m_chara18);
            }
        } else {
            code = GetCharacterCode(m_modelc8->m_chara18);
        }
    }
    voice.append(code);
    voice.append("_000", 4);
    if (QuestVoice* player = g_1415681b8->m_voice948) {
        player->PlayNamed(0x146, const_cast<char*>(voice.c_str()), 0);
    }
}

void QuestNpcObject::OnPickUp(int player) {
    m_unkd0 = 1;
    SetState(1);
    QuestNpcBattle* battle = g_1415681c0;
    QuestNpcQuestSystem* quest = g_1415681b8;
    QuestNpcPlayer* target = battle->GetPlayer(player);
    QuestNpcPlayer* local = battle->GetPlayer(battle->m_list7c.GetLocal());
    if (!local || local->m_state1288 == 0xd5) {
        return;
    }
    if (local->m_talk1fd0.Func0f260() && local->m_talk1fd0.Func0f490()) {
        return;
    }
    if (!target || !m_modelc8 || GetCastValue() < 0 || !quest) {
        return;
    }
    QuestNpcCast* cast = quest->FindCast(m_castIda0);
    if (!cast) {
        return;
    }
    if (cast->m_links2e8 && !(cast->m_flags304 & 2)) {
        return;
    }
    m_unkd0 = 0;
    Eva::EmVector direction = target->m_position1a70 - m_position60;
    m_modelc8->TurnTo(direction);
    target->StopAction();
    PlayVoice();
    if (target->m_mode15c0 != 1) {
        target->SetMode(1);
    }
    int talk = -1;
    if (QuestNpcCast* own = sub_1408147f0(target)) {
        own->SetTalking(0);
        talk = own->GetTalkValue();
    }
    m_modelc8->PlayTalkMotion();
    if (!g_1415681b8) {
        return;
    }
    QuestNpcScript* script = g_1415681b8->m_script940;
    if (!script) {
        return;
    }
    int index = cast->m_spec40.GetQuestCharaId() - 50;
    int special = index >= 0 && static_cast<unsigned int>(index) < 7;
    int castId = m_castIda0;
    if (special) {
        script->Talk(castId);
    } else {
        script->TalkTo(GetCastValue(), castId, talk);
    }
    m_talkPlayer90 = player;
}

void QuestNpcObject::vf15(int arg) {
    SetState(0);
    if (m_talkPlayer90 >= 0) {
        if (QuestNpcCast* cast = sub_1408147f0(g_1415681c0->GetPlayer(m_talkPlayer90))) {
            cast->SetTalking(1);
        }
    }
}

void QuestNpcObject::vf18() {
    QuestNpcQuestSystem* quest = g_1415681b8;
    if (!quest) {
        return;
    }
    if (QuestNpcCast* cast = quest->GetCast(m_castIda0)) {
        if (cast->m_kind358 == 2 || cast->m_kind358 == 5 || cast->m_kind358 == 6) {
            cast->ForEachLink(&QuestNpcCast::Notify);
        }
    }
}

void QuestNpcObject::PlayIdle(int sound) {
    m_sound98 = sound;
    if (m_modelc8) {
        m_modelc8->PlayIdleMotion();
        m_modelc8->SetSound(m_sound98);
    }
}

void QuestNpcObject::PlaySound(int kind, int id) {
    QuestNpcQuestSystem* quest = g_1415681b8;
    if (kind == 10) {
        float volume = 0.0f;
        if (QuestNpcSoundEntry* entry = sub_140808830(quest->m_sounds928, id, &volume, quest->m_sound750)) {
            sub_14023ee80(entry->m_sheet02, entry->m_cue04, 1, -1);
        }
    } else {
        sub_14023ee80(kind, id, 1, -1);
    }
    m_sound98 = -1;
}

void QuestNpcObject::UpdateTalk() {
    QuestNpcQuestSystem* quest = g_1415681b8;
    QuestNpcScript* script = quest->m_script940;
    int local = g_1415681c0->m_list7c.GetLocal();
    int talk = m_talkPlayer90;
    if (local != talk) {
        return;
    }
    if (talk >= 0) {
        QuestNpcPlayer* player = g_1415681c0->GetPlayer(talk);
        if (player && sub_140120650(player->m_mode15c0)) {
            m_talkState94 = 0;
            if (script && script->GetState()) {
                script->GetState()->Resume(0, 1);
            }
            if (!sub_140806580(quest->m_session930)) {
                g_141581a00->Request(1, 0, static_cast<unsigned char>(m_castIda0), 0);
            }
        }
    }
    switch (m_talkState94) {
    case 1:
        PlayIdle(m_sound98);
        m_talkState94 = 0;
        break;
    case 2:
        m_soundKind9c = m_sound98 / 1000;
        m_sound98 %= 1000;
        PlaySound(m_soundKind9c, m_sound98);
        m_talkState94 = 0;
        break;
    case 3:
    case 4:
        if (script && script->GetState() && script->GetState()->IsDone()) {
            vf18();
            m_talkState94 = 0;
        }
        break;
    case 5:
        if (script && script->GetState()) {
            SetCastValue(script->GetState()->m_value1fc + 1);
        }
        break;
    default:
        if (m_modelc8 && GetState() == 0 && !m_modelc8->IsTalking() && !m_modelc8->IsReplying()) {
            m_modelc8->PlayReplyMotion();
            Eva::EmVector rotation = m_modelc8->m_rotation60;
            m_modelc8->TurnTo(rotation);
            m_talkPlayer90 = -1;
            if (!sub_140806580(quest->m_session930)) {
                g_141581a00->Request(1, 0, static_cast<unsigned char>(m_castIda0), 0);
            }
        }
        if (script && script->GetState() && script->GetState()->IsDone() && GetState() == 1) {
            SetCastValue(script->GetState()->m_value1fc);
            vf15(-1);
        }
        break;
    }
}

void QuestNpcObject::Load(int chara, int costume, int mob) {
    if (m_modelc8) {
        m_modelc8->Load(chara, costume, mob);
    }
    m_unk80 = 1;
}

void QuestNpcObject::SetFlags(int flags, int enable) {
    unsigned int value = m_flags50;
    m_flags50 = enable ? (value | flags) : (value & ~flags);
    if (QuestNpcCast* cast = QmlIdToEventCast(m_castIda0)) {
        value = cast->m_flags2f8;
        value = enable ? (value | flags) : (value & ~flags);
        cast->m_flags2f8 = value;
        m_flags50 = value;
    }
}

void QuestNpcObject::SetState(int state) {
    m_state84 = state;
    if (QuestNpcCast* cast = QmlIdToEventCast(m_castIda0)) {
        cast->SetState(state);
    }
}

void QuestNpcObject::SetCastValue(int value) {
    if (QuestNpcCast* cast = QmlIdToEventCast(m_castIda0)) {
        cast->SetValue(value);
    }
}

void QuestNpcObject::vf03() {
    if (!m_modelc8) {
        return;
    }
    QuestNpcQuestSystem* quest = g_1415681b8;
    QuestNpcCast* source = quest->GetCastAt(m_castIda0);
    QuestNpcCast* target = quest->GetCastAt(m_castIda4);
    if (source && target && !target->IsIdle()) {
        int chara = source->m_spec40.GetQuestCharaId();
        target->m_spec40.SetQuestChara(chara);
    }
    m_modelc8->CreateChara();
    if (Common::IChara* chara = m_modelc8->m_chara10) {
        chara->vf66(m_position60, 0);
    }
}

void QuestNpcObject::Update(float elapsed) {
    if (QuestNpcCast* cast = QmlIdToEventCast(m_castIda0)) {
        if (cast->m_flags2f8 & 0x10000000) {
            SetFlags(0x20000000, (cast->m_flags2f8 >> 29) & 1);
            SetFlags(0x40000000, (cast->m_flags2f8 >> 30) & 1);
            SetFlags(0x80000000, cast->m_flags2f8 >> 31);
        }
    }
    if (!TestFlags(0x10000000)) {
        return;
    }
    if (!(g_1415681c0->m_flags24 & 0x40)) {
        return;
    }
    if (g_1415681c0->m_pause6f28 != 0) {
        return;
    }
    if (QuestNpcQuestSystem* quest = g_1415681b8) {
        if (QuestNpcCast* cast = quest->GetCast(m_castIda0)) {
            if (cast->m_links2e8 && !(cast->m_flags304 & 2)) {
                SetFlags(0x40000000, 0);
                SetFlags(0x80000000, 0);
            }
        }
    }
    if (m_modelc8) {
        m_modelc8->Update(elapsed);
        if (Common::IChara* chara = m_modelc8->m_chara10) {
            chara->vf66(m_position60, 0);
        }
        m_modelc8->SetBodyCollision(TestFlags(0x20000000));
    }
    UpdateTalk();
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
