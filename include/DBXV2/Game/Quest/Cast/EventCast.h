#pragma once
#include <string>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Quest/EventMobSpec.h"

namespace XG {
namespace Game {
namespace Battle {
class Mob;
}  // namespace Battle
namespace Quest {
class QuestNpcObject;
namespace Attach {
class AttachRoll;
}  // namespace Attach

// Quest tuning values in writable data. GUESS: names.
extern float g_141112ed8;  // 1500: default life cap
extern float g_141112edc;  // 1500: ki cap
extern float g_141112ee0;  // stat14/15 cap
extern float g_141112ee4;  // 0.15: hit flash time

namespace Cast {
struct CastPacket;

class EventCast;
struct CastVoice;
}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG

// The cast registered under a script id (sub_140814790).
XG::Game::Quest::Cast::EventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {
namespace Cast {

// GUESS: per-player quest statistics (dat_14157f958). The figure casts
// report what happens to them here.
struct CastDamageEntry {
    unsigned char m_val00;
    unsigned char m_pad01[0x03];
    unsigned short m_value04;
    unsigned char m_pad06[0x02];
    float m_val08;
    unsigned char m_pad0c[0x10];
    unsigned char m_val1c;
    unsigned char m_pad1d[0x03];
    float m_val20;
    float m_val24;
    float m_val28;
    float m_val2c;
    float m_val30;
    unsigned char m_pad34[0x08];
    unsigned short m_val3c;
};
struct CastDamageSub {
    unsigned char m_pad00[0x08];
    unsigned char m_val08;
};

struct CastDamage {
    CastDamageEntry* GetEntry(int player);   // sub_1407f9d20
    CastDamageSub* GetSub();                 // sub_1407f9dc0
    void SetCount(int player, int count);    // sub_1407f9ed0
    void Reset(int player);                  // sub_1407fa4d0
    void Record53(int player, int which);    // sub_1407fb180
    void Record54Done(int player);           // sub_1407fb2b0
    void Record44(int player, int value);    // sub_1407fb370
    void Record46(int player, int which);    // sub_1407fb470
    void Record54Start(int player);          // sub_1407fb7e0
    void RecordDown(int player);             // sub_1407fa5d0
    void RecordAttach(int player);           // sub_1407faa80
    void RecordDownEnemy();                  // sub_1407fa560
    void RecordDownAlly();                   // sub_1407fa660
    void Func7FA3D0(int player, float value);         // sub_1407fa3d0
    void Func7FA250(int player, float value);         // sub_1407fa250
    void Func7FA350(int player, float value);         // sub_1407fa350
    void Func7F9F50(int player, unsigned int value);  // sub_1407f9f50
    void Func7FA450(int player, float value);         // sub_1407fa450
    void Func7FA170(int player, unsigned int value);  // sub_1407fa170
    void Func7FA070(int player, float value);         // sub_1407fa070
    void Func7FA0F0(int player, float value);         // sub_1407fa0f0
    void Func7FA2D0(int player, unsigned int value);  // sub_1407fa2d0
    void Func7FA1F0(unsigned int value);              // sub_1407fa1f0
};
extern CastDamage* g_14157f958;
struct CastOnlineState {
    unsigned char m_pad00[0x54];
    int m_flag54;
};
extern CastOnlineState* g_14157f0b0;

// RTTI QlocEventCastLayoutFixer (vtable dat_14110f440): an empty polymorphic
// base that puts the vtable pointer first. EventCast's destructor restores
// its vtable last; its deleting destructor is 0x1407dda20.
class QlocEventCastLayoutFixer {
public:
    virtual ~QlocEventCastLayoutFixer() {}
};

// One 0x40-byte entry of the cast's request list (+0x08). AddEntry
// (0x1407df500) appends one unless an entry with the same id is already
// listed; the demo update consumes the entry whose code matches the cast.
// GUESS: names.
struct CastEntry {
    int m_value00;
    int m_value04;
    int m_code08;
    int m_value0c;
    int m_flags10;
    float m_value14;
    std::string m_name18;
    int m_id38;
};

// The cast's spawn record (0x4c bytes; the quest data's copy is at +0x38,
// the cast's own copy at +0x288). CopyFrom skips +0x04 and the code at
// +0x08. GUESS: names.
struct CastData {
    CastData()
        : m_id00(-1), m_value04(-1), m_value0c(0), m_chara10(-1), m_value14(0), m_value18(0),
          m_kind1c(0), m_value20(0), m_value24(0xf), m_value28(5), m_value2c(-1), m_value30(0),
          m_flags34(0), m_move38(0) {
        for (int i = 0; i < 9; i++) {
            m_subSkills3a[i] = -1;
        }
    }
    void CopyFrom(const CastData* source);  // 0x1407ddf40

    int m_id00;
    int m_value04;
    char m_code08[4];
    int m_value0c;
    int m_chara10;
    int m_value14;
    int m_value18;
    int m_kind1c;
    int m_value20;
    int m_value24;
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_flags34;
    short m_move38;
    short m_subSkills3a[9];
};
static_assert(sizeof(CastData) == 0x4c, "CastData size");

// The player setup a cast fills in for the battle (the 0x1f0-byte quest
// player setup; see QuestPlayerSetup). GUESS: names.
struct CastSetup {
    int m_chara00;
    int m_costume04;
    unsigned char m_unknown08[0x14 - 0x08];
    int m_ally14;
    int m_kind18;
    int m_level1c;
    int m_type20;
    short m_parts24;
    short m_parts26;
    short m_parts28;
    short m_parts2a;
    short m_parts2c;
    short m_parts2e;
    int m_value30;
    short m_skills34[9];
    short m_subSkills46[9];
    unsigned char m_unknown58[0xa0 - 0x58];
    int m_stats_a0[5];
    int m_partsb4;
    int m_partsb8;
    short m_valuebc;
    unsigned char m_unknownbe[0x1f0 - 0xbe];
};
static_assert(sizeof(CastSetup) == 0x1f0, "CastSetup size");

// The casts linked to this one (+0x2e8): ForEach visits them instead of
// the cast itself. GUESS: names.
struct CastLinks {
    CastLinks() : m_group00(-1), m_leader04(-1) {}

    int m_group00;
    int m_leader04;  // the member with the flag 2 at +0x304
    std::vector<EventCast*> m_casts08;
};

// RTTI EventCast (vtable dat_14110f450, 151 slots, 0x470 bytes): a
// character the event quest script controls (mob, NPC, figure, player or
// Shenron). It keeps the cast's spawn record, its EventMobSpec (stats and
// skills), its talk/demo request list and up to six attachments (quest
// effects such as power up or hypno, AttachRoll subclasses). Slots whose
// bodies live elsewhere are inline (their emitted copies were folded into
// other TUs). GUESS: all slot and field names.
class EventCast : public QlocEventCastLayoutFixer {
public:
    EventCast();            // 0x1407dd510
    ~EventCast() override;  // 0x1407dd8b0; deleting 0x1407dd960

    virtual void vf01();                            // 0x1407dda90: type from the player table
    virtual void vf02(void* party) {}
    virtual void vf03() {}
    virtual void vf04() {}
    virtual void vf05() {}
    virtual void vf06(void* target, void* source) {}
    virtual void vf07() {}
    virtual void vf08(int a, int b) {}
    virtual void vf09(float delta) {}
    virtual void vf10(float delta);                 // 0x1407df1a0: update
    virtual void vf11(float delta);                 // 0x1407e0dd0: timers
    virtual void vf12(float delta);                 // 0x1407df150
    virtual void vf13(float delta) {}
    virtual int vf14(int player) {
        vf73(player);
        return 0;
    }
    virtual void vf15(int unused, int code, int master, int state);  // 0x1407e0bf0
    virtual void vf16() {}
    virtual void SetAction(int action, int arg) {}  // [17] +0x88
    virtual void vf18() {}
    virtual void vf19(int a, int b, int c) {}
    virtual void vf20() {}
    virtual void JoinAlly() {}                      // [21] +0xa8
    virtual void vf22() {}
    virtual void vf23() {}
    virtual void vf24(float ratio, int value) {}
    virtual void SetState(int state, int value) {}  // [25] +0xc8
    virtual void vf26() {}
    virtual void vf27(int value);                   // 0x1407de690
    virtual void vf28();                            // 0x1407de6c0
    virtual void vf29(int on) { SetFlag2f8(0x100, on); }
    virtual void vf30(int on, float value) {
        if (on) {
            m_flags2f8.b9 = 1;
            vf101(value > 0.1f ? value : 0.1f);
        } else {
            m_flags2f8.b9 = 0;
            vf101(0.0f);
        }
    }
    virtual void vf31(int id, int kind, float damage, int keep, int player) {}
    virtual void SetPosition(const Eva::EmVector* pos, const Eva::EmVector* dir) { m_pos320 = *pos; }
    virtual void vf33() {}
    virtual void vf34() {}
    virtual void SetTeamSide(int side);             // [35] 0x1407dfc30
    virtual void vf36(int on) {
        if (!m_flags2fc.b1) {
            m_flags2f8.b12 = on != 0;
        }
    }
    virtual Battle::Mob* vf37() { return nullptr; }
    virtual QuestNpcObject* vf38() { return nullptr; }
    virtual void vf39(int value) {}
    virtual void vf40(EventMobBattleParam* param, int reset, int copy330, int unused, int useParam) {}
    virtual void vf41();                            // 0x1407df410
    virtual void vf42() {}
    virtual void vf43() {}
    virtual void vf44(int value, float time, int extra);  // 0x1407de000
    virtual void vf45();                            // 0x1407df2b0
    virtual void vf46(int which);                   // 0x1407de090
    virtual void vf47();                            // 0x1407de0a0
    virtual void vf48();                            // 0x1407de770
    virtual void vf49();                            // 0x1407ddb10
    virtual void vf50(int player) {}
    virtual void vf51(int a, int b);                // 0x1407de720
    virtual void vf52();                            // 0x1407de6d0
    virtual void vf53(int which);                   // folded into an empty stub
    virtual void vf54(int which, int extra);        // folded into an empty stub
    virtual void vf55(int a, int slot) {}
    virtual void vf56(int kind) {}
    virtual void vf57(int a, int b, int c, int d, int e) {}
    virtual void vf58(int owner, float life, float lifeMax, float value310, float ki,
                      float value30c, float life318) {}
    virtual void vf59(int a, int b) {}
    virtual void vf60(int a, int b, const Eva::EmVector& pos, const Eva::EmVector& dir) {}
    virtual void vf61(int arg) {}
    virtual void SetGoal(int code) {}               // [62] +0x1f0
    virtual void vf63(int value, const char* name);  // 0x1407df490
    virtual void vf64() {}
    virtual void vf65(int on, int a, int b, float x, float y, float z) {}
    virtual int vf66() { return 0; }
    virtual int vf67() { return 1; }
    virtual int vf68() { return 0; }
    virtual int vf69() { return m_flags2f8.b4; }
    virtual int vf70() { return m_flags2f8.b6; }
    virtual int vf71() { return m_flags2f8.b8; }
    virtual int vf72();                             // 0x1407de810
    virtual int vf73(int player);                   // 0x1407de7c0
    virtual int vf74();                             // 0x1407decc0
    virtual int vf75() { return GetTeam() >= 0; }
    virtual int vf76();                             // 0x1407dea80
    virtual int vf77(int value);                    // 0x1407de830
    virtual int vf78() { return m_state354 == 1 || m_state354 == 8; }
    virtual int vf79(EventCast* other) { return 0; }
    virtual int vf80(int player) { return 0; }
    virtual int vf81() { return 0; }
    virtual int vf82() { return -1; }
    virtual int vf83() { return -1; }
    virtual int vf84() { return -1; }
    virtual int GetTeam() { return m_team34c; }     // [85] +0x2a8
    virtual __int64 vf86() { return -1; }
    virtual int GetStage();                         // [87] 0x1407de610
    virtual void SetMode(int mode) { m_kind2dc = mode; }  // [88]
    virtual void SetStage(int stage) {              // [89]
        int old = m_stage35c;
        m_previousStage360 = old;
        m_stage35c = stage;
        vf124(old, stage);
    }
    virtual void vf90(__int64 value) {}
    // GUESS: true when the player of a player's character has left; the name
    // misleads. No override is written yet, this one always returns 0.
    virtual int IsPlayerSide() { return 0; }        // [91] +0x2d8
    virtual int vf92();                             // 0x1407de890
    virtual int IsLocal() { return 0; }             // [93] +0x2e8
    virtual int vf94() { return m_owner380 != GetPlayerIndex(); }
    virtual int vf95() { return -1; }
    virtual int vf96() { return -1; }
    virtual int vf97() { return 0; }
    virtual int vf98() { return 0; }
    virtual int vf99() { return -1; }
    virtual void SetSkin(int skin) { m_skin3fc = skin; }  // [100]
    virtual void vf101(float value) { m_value370 = value; }
    virtual void vf102(int on, int mask, float value) {
        if (on) {
            m_flags3e0 |= mask;
        } else {
            m_flags3e0 &= ~mask;
        }
        if (mask & 1) {
            m_value3e4 = value;
        }
        if (mask & 2) {
            m_value3e8 = value;
        }
        if (mask & 4) {
            m_value3ec = value;
        }
    }
    virtual void vf103(int value) {}
    virtual void vf104(int value) {}
    virtual void vf105() {}
    virtual void vf106() {}
    virtual void vf107() {}
    virtual int vf108(int id, int code, int master) { return 0; }
    virtual void vf109(int value) {}
    virtual int vf110() { return -1; }
    virtual int vf111() { return 0; }
    virtual int vf112();                            // 0x1407de970
    virtual void vf113(int value) {}
    virtual int vf114() { return -1; }
    virtual void vf115(const CastData* data, EventMobSpec* spec) {}
    virtual void vf116(CastSetup* setup) {}
    virtual int vf117() { return 0; }
    virtual int vf118() { return 0; }
    virtual void vf119(int owner) { m_owner380 = owner; }
    virtual void vf120(float delta) {}
    virtual void vf121(int on) {}
    virtual void vf122() {}
    virtual void vf123(float value) {}
    virtual void vf124(int old, int stage) {}
    virtual void vf125(int a, int b, float value) {}
    virtual void vf126(int id, int kind, float damage, int keep, int player) {}
    virtual void vf127(int value) {}
    virtual void PlayEffect(int kind, int value, int extra) {}  // [128] +0x400
    virtual void vf129(int value) {}
    virtual void vf130(int id, int value) {}
    virtual void vf131() {}
    virtual int vf132() { return m_owner380; }
    virtual int vf133(const CastPacket* packet) { return 0; }
    virtual int vf134(const CastPacket* packet) { return 0; }
    virtual int vf135(const CastPacket* packet) { return 0; }
    virtual int vf136(const CastPacket* packet) { return 0; }
    virtual int vf137(const CastPacket* packet) { return 0; }
    virtual int vf138(const CastPacket* packet) { return 0; }
    virtual int vf139(const CastPacket* packet) { return 0; }
    virtual int vf140(const CastPacket* packet) { return 0; }
    virtual int vf141(const CastPacket* packet) { return 0; }
    virtual void vf142(unsigned int flags) {}
    virtual void vf143(int kind, int a, int b) {}
    virtual void vf144(int request, int player);    // 0x1407df300
    virtual void vf145(int id) {}
    virtual void vf146(int team) {}
    virtual void vf147() {}
    virtual void vf148() {}
    virtual void vf149(int code) {}
    virtual void vf150();                           // 0x1407df340

    void SendAttach5Event0(int value);              // 0x1407dda60
    void ProcessRequest();                          // 0x1407ddb60
    void StandUp();                                 // 0x1407dddb0
    void SetRequest(int request, int player);       // 0x1407dde30
    void CopyChara(EventCast* other);               // 0x1407ddeb0
    void CopyData(CastData* out);                   // 0x1407ddfe0
    void UpdateDemo();                              // 0x1407de0f0
    void AddAttach(unsigned int slot);              // 0x1407de3a0
    int GetStage35c();                              // 0x1407de3d0
    EventCast* GetMaster() {                        // 0x1407de3e0
        EventCast* master = this;
        if (vf94()) {
            master = QmlIdToEventCast(vf132());
        }
        return master;
    }
    int GetPlayerIndex();                           // 0x1407de420
    int GetAttach5Value();                          // 0x1407de430
    const wchar_t* GetName();                       // 0x1407de450
    int GetSide();                                  // 0x1407de4b0
    int IsBusy();                                   // 0x1407de510
    int IsActionDone();                             // 0x1407de8c0
    int IsActionReady();                            // 0x1407de960
    int CanTalk();                                  // 0x1407de980
    int IsLocalTurn();                              // 0x1407de9b0
    int IsDown();                                   // 0x1407dea00
    int IsSpawned();                                // 0x1407dea90
    // The name misleads: true for a player's character (m_state358 is 0) whose
    // player is still in the game, that is, while IsPlayerSide() is 0.
    int IsLeaving();                                // 0x1407ded20
    int IsAttachReady();                            // 0x1407ded50
    int IsLocalPlayerChara();                       // 0x1407dedf0
    int HasAttach(unsigned int slot);               // 0x1407dee30
    void Warp(int player, int notify);              // 0x1407dee50
    void SetName(const char* name, int notify);     // 0x1407def40
    void SetStats(EventMobBattleParam* param);      // 0x1407df440
    int AddEntry(int kind, int code, int value08, int value0c, int value10, float value14,
                 const char* name, int id);         // 0x1407df500
    void SendAttach5Event2(int value);              // 0x1407df740
    void SendAttach5Event7(int value);              // 0x1407df770
    void SendAttach5Event8();                       // 0x1407df7a0
    void SendAttach5Event1(int value, int extra);   // 0x1407df7d0
    void SendAttach5Event6();                       // 0x1407df800
    void Appear();                                  // 0x1407df830
    void SendAttach5Event5(int value);              // 0x1407df8c0
    void SendAttach5Event4(int value);              // 0x1407df8f0
    void SendAttach5Event3(int value, int extra);   // 0x1407df920
    void SendAttach2Event6(int value);              // 0x1407df950
    void SendAttach2Event7();                       // 0x1407df980
    int AppearWithEntry(int value00, int value04, int code, int value0c, int flags,
                         const char* name, int id);  // 0x1407df9b0
    void ResetMotion();                             // 0x1407dfa90
    void SendCharaState();                          // 0x1407dfac0
    void SendAttach3Event0(int value);              // 0x1407dfb80
    void Set40c(int a, int b);                      // 0x1407dfbb0
    void SetStages(int stage, int previous);        // 0x1407dfbc0
    void SetLife318(float value);                   // 0x1407dfbd0
    void SetGuard(int guard);                       // 0x1407dfc20
    int FillSetup(CastSetup* setup);                // 0x1407dfc40
    void FillLobbyEntry(CastSetup* setup);          // 0x1407e00b0
    void ApplySetup(CastSetup* setup);              // 0x1407e03f0
    void SetLife318Spec(float value);               // 0x1407e08a0
    void CopySkills(EventCast* other);              // 0x1407e0900
    void Setup(void* party, CastData* data);        // 0x1407e09c0
    void Set414(int a, int b);                      // 0x1407e0bd0
    void SetFlag16();                               // 0x1407e0d40
    void ClearFlag16();                             // 0x1407e0d50
    void SetScale(int scale);                       // 0x1407e0d60
    void Refresh();                                 // 0x1407e0da0
    void Snapshot();                                // 0x1407e0fb0
    void Init(CastSetup* setup);                    // 0x1407e10c0
    void Load(CastSetup* setup, void* party, int index);  // 0x1407e1490
    void CreateAttach(unsigned int slot);           // 0x1407e1bd0
    void ForEach(void (*fn)(EventCast*, int), int value);  // 0x1407e1e70
    void ForEach(void (*fn)(EventCast*));           // 0x1407e1f30
    int ForAll(int (*fn)(EventCast*, int), int value);  // 0x1407e1fd0
    int ForAll(int (*fn)(EventCast*));              // 0x1407e20a0

protected:
    __forceinline void ApplySetupBody(CastSetup* setup);
    inline int FindGbbLocation(const std::string& name, Eva::EmVector* pos, Eva::EmVector* dir);
    int GetVoiceId() { return m_value368; }
    void SetFlag2f8(unsigned int bit, int on) {
        if (on) {
            m_flagWord2f8 |= bit;
        } else {
            m_flagWord2f8 &= ~bit;
        }
    }
    void SetKi31c(float value) {
        value = value > 0.0f ? value : 0.0f;
        m_value31c = value < g_141112edc ? value : g_141112edc;
    }
    inline int GetHypnoValue(int which);

public:
    // Flag words: bit fields the setters assign from conditions.
    struct Flags {
        unsigned int b0 : 1;
        unsigned int b1 : 1;
        unsigned int b2 : 1;
        unsigned int b3 : 1;
        unsigned int b4 : 1;
        unsigned int b5 : 1;
        unsigned int b6 : 1;
        unsigned int b7 : 1;
        unsigned int b8 : 1;
        unsigned int b9 : 1;
        unsigned int b10 : 1;
        unsigned int b11 : 1;
        unsigned int b12 : 1;
        unsigned int b13 : 1;
        unsigned int b14 : 1;
        unsigned int b15 : 1;
        unsigned int b16 : 1;
        unsigned int b17 : 1;
        unsigned int b18 : 1;
        unsigned int b19 : 1;
        unsigned int b20 : 1;
        unsigned int b21 : 1;
        unsigned int b22 : 1;
        unsigned int b23 : 1;
        unsigned int b24 : 1;
        unsigned int b25 : 1;
        unsigned int b26 : 1;
        unsigned int b27 : 1;
        unsigned int b28 : 1;
        unsigned int b29 : 1;
        unsigned int b30 : 1;
        unsigned int b31 : 1;
    };

    std::vector<CastEntry> m_entries08;
    int m_value20;
    int m_value24;
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_value34;
    CastData* m_data38;
    EventMobSpec m_spec40;
    CastData m_data288;
    int m_playerIndex2d4;
    int m_role2d8;
    int m_kind2dc;
    int m_value2e0;
    CastLinks* m_links2e8;
    int m_side2f0;
    unsigned int m_level2f4;
    union {
        unsigned int m_flagWord2f8;
        Flags m_flags2f8;
    };
    union {
        unsigned int m_flagWord2fc;
        Flags m_flags2fc;
    };
    unsigned int m_attachMask300;
    unsigned int m_flags304;
    float m_life308;
    float m_value30c;
    float m_value310;
    float m_lifeMax314;
    float m_value318;
    float m_value31c;
    Eva::EmVector m_pos320;
    int m_value330;
    int m_value334;
    int m_value338;
    int m_value33c;
    int m_value340;
    int m_value344;
    int m_value348;
    int m_team34c;
    int m_value350;
    int m_state354;
    int m_state358;
    int m_stage35c;
    int m_previousStage360;  // the stage before the last change
    int m_value364;
    int m_value368;
    int m_value36c;
    float m_value370;
    float m_value374;
    float m_value378;
    float m_value37c;
    int m_owner380;
    int m_move384;
    int m_value388;
    char m_value38c;
    int m_value390;
    int m_value394;
    int m_value398;
    int m_value39c;
    float m_scale3a0;
    int m_value3a4;
    int m_chara3a8;
    int m_value3ac;
    int m_request3b0;
    int m_requestPlayer3b4;
    std::string m_location3b8;
    float m_timer3d8;
    float m_timer3dc;
    int m_flags3e0;
    float m_value3e4;
    float m_value3e8;
    float m_value3ec;
    int m_value3f0;
    int m_value3f4;
    int m_value3f8;
    int m_skin3fc;
    int m_value400;
    int m_value404;
    int m_value408;
    int m_value40c;
    int m_value410;
    int m_value414;
    int m_value418;
    int m_value41c;
    int m_value420;
    Attach::AttachRoll* m_attach428[6];
    int m_dirty458;
    float m_snapLife45c;
    int m_snapChara460;
    int m_snapState464;
    unsigned int m_snapFlags468;
    unsigned int m_snapFlags46c;
};
static_assert(sizeof(EventCast) == 0x470, "EventCast size");

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
