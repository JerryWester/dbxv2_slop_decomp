#pragma once
#include "Game/Common/FrameTiming.h"
#include "Eva/EmMath.h"

#include <string>
#include "Game/Quest/ChangeEvent.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Local views of the battle and quest objects the quest change
// events (ChangeFade, ChangeRecovery) use; only the members they touch.
struct ChangeQuestChara {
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
    virtual void vf29() = 0;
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
    virtual void SetStage(int stage) = 0;  // [89]

    void SetName(const char* name, int notify);  // sub_1407def40
    void SetNameId(int id, int notify);          // sub_1407dee50
    void Reset();                                // sub_1407dfa90
};
ChangeQuestChara* FindQuestChara(ChangeChara* chara);  // sub_1408147f0

struct ChangeMapObject;

struct ChangeArea {
    void SetGate(int stage, int target, int state);  // sub_140266f40

    unsigned char m_unknown000[0x928];
    int m_area928;
    int m_target92c;  // the area being changed to
};

// GUESS: names. A stage's gate table entry, and the table of every stage's
// gates (0x49 stages of 9 gates).
struct ChangeStageGate {
    const char* m_name00;
    int m_target08;
    unsigned char m_unknown0c[0x18 - 0x0c];
    int m_team18;  // 0: any
    unsigned char m_unknown1c[0x20 - 0x1c];
};
struct ChangeStageGates {
    ChangeStageGate* FindGate(int stage, int target);           // sub_14014af70
    ChangeStageGate* FindGateByName(int stage, const char* name);  // sub_14014afc0
    int GetExtraByTarget(int stage, int target);                // sub_14014b080
    int GetExtraByName(int stage, const char* name);            // sub_14014b0d0
    int GetTarget(int stage, int index);                        // sub_14014b150
};

// GUESS: names. The gate lock of the field, and its owner.
struct ChangeGateLock {
    int IsBusy();                   // sub_1401ad5b0
    int IsPending();                // sub_1401ad610
    int IsLocked();                 // sub_1401ad5d0
    void Unlock();                  // sub_1401adae0
    void Lock(int force, int gate);  // sub_1401ad870
};
struct ChangeFieldFade {
    void Start();  // sub_1401e0a00
};
struct ChangeField {
    void PlaySe(int id);  // sub_1401b4240

    unsigned char m_unknown00000[0x1b4a8];
    ChangeGateLock m_lock1b4a8;
    unsigned char m_unknown1b4a9[0x1ba70 - 0x1b4a9];
    ChangeFieldFade m_fade1ba70;
};

// GUESS: names. A player's gate warp request.
struct ChangeWarp {
    void Clear() {
        m_chara00 = nullptr;
        m_gate08 = nullptr;
        m_value10 = -1;
        m_active14 = 0;
        m_value30 = 0;
        m_value18 = -1;
        m_offset20 = Eva::EmMathConst::vW;
    }
    void Start(ChangeChara* chara, ChangeMapObject* gate) {
        m_chara00 = chara;
        m_gate08 = gate;
        m_offset20 = Eva::EmMathConst::vW;
        m_active14 = 1;
        m_value18 = -1;
    }

    ChangeChara* m_chara00;
    ChangeMapObject* m_gate08;
    int m_value10;
    int m_active14;
    int m_value18;
    unsigned char m_unknown1c[0x20 - 0x1c];
    Eva::EmVector m_offset20;
    int m_value30;
    unsigned char m_unknown34[0x40 - 0x34];
};

struct ChangeMotion {
    int IsPlaying();  // sub_1400ef230
};

// GUESS: names. A map object (a gate, a spawn point): its name and its
// world matrix.
struct ChangeMapObject {
    unsigned char m_unknown00[0x28];
    std::string m_name28;
    unsigned char m_unknown48[0xa0 - 0x48];
    Eva::EmMatrix m_matrixa0;
};

// GUESS: names. The character's link to the gate it stands at.
struct ChangeGateLink {
    ChangeMapObject* GetGate();  // sub_14010f260
    int IsReady();               // sub_14010f490

    unsigned char m_unknown000[0x50];
    void* m_target050;
    int m_target058;
    unsigned char m_unknown05c[0x164 - 0x5c];
    int m_mode164;

    void Clear() {
        m_mode164 = -1;
        m_target050 = nullptr;
        m_target058 = -1;
    }
};

// GUESS: name. The character's AI.
struct ChangeAi {
    void Stop();  // sub_1401023a0
};

// GUESS: names. The character's controller and its input.
struct ChangeInput {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual int IsIdle() = 0;  // [6]
};
struct ChangeController {
    unsigned char m_unknown00[0xf0];
    ChangeInput* m_inputf0;
};

struct ChangeChara {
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
    virtual void vf29() = 0;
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
    virtual void Halt() = 0;          // [63]
    virtual void Stop(int mode) = 0;  // [64]
    virtual int IsStopped() = 0;      // [65]

    void SetSkill(int skill);    // sub_1400c4570 (AreaChange passes 1 after a change)
    void SetMotion(int motion);  // sub_1400c3be0
    int GetArea();               // sub_1400c95f0
    ChangeController* GetController();  // sub_1400c8bc0
    void SetPosition(const Eva::EmVector& pos, int mode);   // sub_1400d9290
    void SetDirection(const Eva::EmVector& dir, int mode);  // sub_1400d8e90
    void SetAngle(float angle, int mode);                   // sub_1400e7950
    void ResetAction();                                     // sub_1400da800
    void SetControl(int enable);                            // sub_1400d9990
    void BeginChange();                                     // sub_1400d6f70
    void EndChange();                                       // sub_1400d6f60
    int GetLife();                                          // sub_1400c9340: 1 or 3 when down
    const Eva::EmVector& GetPos() const { return *reinterpret_cast<const Eva::EmVector*>(m_pos1a70); }
    const Eva::EmVector* GetDir() const { return reinterpret_cast<const Eva::EmVector*>(m_dir1cd0); }

    unsigned char m_unknown0008[0x44 - 0x08];
    int m_player44;
    unsigned char m_unknown0048[0x78 - 0x48];
    unsigned int m_flags78;
    unsigned char m_unknown007c[0xa00 - 0x7c];
    ChangeAi* m_aia00;
    unsigned char m_unknown0a08[0x11d0 - 0xa08];
    ChangeMotion m_motion11d0;
    unsigned char m_unknown11d1[0x1288 - 0x11d1];
    int m_motionId1288;
    unsigned char m_unknown128c[0x15c0 - 0x128c];
    int m_state15c0;
    unsigned char m_unknown15c4[0x1a70 - 0x15c4];
    // Plain floats: an EmVector member would align the whole view to 16 and
    // move every field after the vtable pointer.
    float m_pos1a70[4];
    unsigned char m_unknown1a80[0x1cd0 - 0x1a80];
    float m_dir1cd0[4];
    unsigned char m_unknown1ce0[0x1fd0 - 0x1ce0];
    ChangeGateLink m_gate1fd0;
    unsigned char m_unknown2138[0x2300 - 0x2138];
    int m_id2300;
};

// GUESS: names. The local player, the lobby state, the area change
// negotiation of a versus match and the area's object in the battle system.
struct ChangeLocal {
    int GetIndex();  // sub_140092050
};
struct ChangeLobby {
    int GetState();  // ICF 0x1400431e0: m_state14
};
struct ChangeAreaNet {
    int Request(int kind, ChangeChara* chara, int target);  // sub_1401a3070
    int GetResult(int player);                             // sub_1401a1da0: 2 accepted, 3 refused
};
struct ChangeAreaObject {
    unsigned char m_unknown00[0x20];
    int m_event20;  // nonzero while an event runs
    int m_mode24;   // the battle phase
    unsigned char m_unknown28[0x34 - 0x28];
    int m_state34;
};

struct ChangeBattleSystem {
    ChangeChara* GetPlayer(int index) {
        if (static_cast<unsigned int>(index) < 14) {
            return m_players3a58[index];
        }
        return nullptr;
    }
    ChangeChara* GetLocalChara() { return GetPlayer(m_local7c.GetIndex()); }
    ChangeLobby* GetLobby() { return &m_lobby58; }

    int IsPaused();              // sub_140156180
    int IsVersus();              // sub_140155f70
    int GetTeam(int player);     // sub_140155020
    void StartWarp();            // sub_140156ee0
    void ResetArea();            // sub_140153ae0
    void SetChangeKind(int kind);  // sub_14016a070

    unsigned char m_unknown0000[0x24];
    unsigned int m_flags24;  // 0x40: the quest music runs (with IsVersus)
    unsigned char m_unknown0028[0x58 - 0x28];
    ChangeLobby m_lobby58;
    unsigned char m_unknown0059[0x7c - 0x59];
    ChangeLocal m_local7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    ChangeChara* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    ChangeField* m_field4a58;
    unsigned char m_unknown4a60[0x4a68 - 0x4a60];
    ChangeArea* m_area4a68;
    unsigned char m_unknown4a70[0x4a80 - 0x4a70];
    ChangeAreaObject* m_object4a80;
    unsigned char m_unknown4a88[0x6f20 - 0x4a88];
    int m_stage6f20;
    int m_area6f24;
    int m_loading6f28;
    unsigned char m_unknown6f2c[0x6f38 - 0x6f2c];
    ChangeStageGates m_gates6f38;
    unsigned char m_unknown6f39[0xd190 - 0x6f39];
    ChangeWarp m_warpsd190[14];
    unsigned char m_unknownd510[0xd5e0 - 0xd510];
    ChangeAreaNet m_netd5e0;
};
extern ChangeBattleSystem* g_1415681c0;

// GUESS: name. A packed RGBA colour passed by reference.
struct ChangeColor {
    explicit ChangeColor(unsigned int value) : m_value(value) {}
    unsigned int m_value;
};

// GUESS: names. The quest session and the quest's stage list.
struct ChangeSession {
    int GetPlayer();   // sub_140805e90
    int IsHost();      // sub_1408064f0
    int IsOffline();   // sub_140806580
    void Notify(int event, int value, int flag);  // sub_1408072d0
};
struct ChangeStageList {
    const short* GetStages();  // sub_1407fc250: 16 stage ids
};
struct ChangeQuestBgm {
    void Stop();  // sub_14081a7c0
};

// GUESS: names. A character placed by the quest (its cast) and the quest's
// cast list.
struct ChangeQuestCast {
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
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual ChangeChara* GetChara() = 0;  // [37]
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
    virtual int IsDead() = 0;     // [67]
    virtual void vf68() = 0;
    virtual void vf69() = 0;
    virtual int IsAlerted() = 0;  // [70]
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
    virtual int GetTeam() = 0;   // [85]
    virtual void vf86() = 0;
    virtual int GetStage() = 0;  // [87]

    int IsHidden();  // sub_1407de8c0

    unsigned char m_unknown008[0x2dc - 0x08];
    int m_kind2dc;            // 2 for an enemy
    unsigned char m_unknown2e0[0x2fc - 0x2e0];
    unsigned int m_flags2fc;  // 0x1000000: GetChara gives the character
    unsigned char m_unknown300[0x358 - 0x300];
    int m_removed358;
};
struct ChangeQuestMap {
    ChangeQuestCast* GetPlayerCast();      // sub_1407e3290
    ChangeQuestCast* GetEnemyCast(int i);  // sub_1407e33f0
    int GetCount();                   // sub_1407e2eb0
    ChangeQuestCast* GetCast(int i);  // sub_1407e2e30
    void Reset();                     // sub_1407e28b0
    void SetArea(int from, int to);   // sub_1407e42a0
};
// GUESS: names. A quest object found by character id (its effect anchor).
struct ChangeQuestObject {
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
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void SetPosition(Eva::EmVector pos, const Eva::EmVector* dir) = 0;  // [32]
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
    virtual void vf95() = 0;
    virtual void vf96() = 0;
    virtual void vf97() = 0;
    virtual void vf98() = 0;
    virtual void vf99() = 0;
    virtual void vf100() = 0;
    virtual void vf101() = 0;
    virtual void vf102() = 0;
    virtual void vf103() = 0;
    virtual void vf104() = 0;
    virtual void vf105() = 0;
    virtual void vf106() = 0;
    virtual void vf107() = 0;
    virtual void vf108() = 0;
    virtual void vf109() = 0;
    virtual void vf110() = 0;
    virtual void vf111() = 0;
    virtual void vf112() = 0;
    virtual void vf113() = 0;
    virtual void vf114() = 0;
    virtual void vf115() = 0;
    virtual void vf116() = 0;
    virtual void vf117() = 0;
    virtual void vf118() = 0;
    virtual void vf119() = 0;
    virtual void vf120() = 0;
    virtual void SetVisible(int visible) = 0;  // [121]
};

struct ChangeQuestSystem {
    // GUESS: names. Quest state bits at +0xc8 that block an area change.
    bool TestFlag(int bit) const { return ((m_flagsc8 >> bit) & 1) != 0; }
    int GetCastCount() { return m_map960 == nullptr ? 0 : m_map960->GetCount(); }
    ChangeQuestCast* GetCast(int index) {
        if (m_map960 != nullptr && index >= 0 && index < m_map960->GetCount()) {
            return m_map960->GetCast(index);
        }
        return nullptr;
    }

    ChangeStageList* GetStageList();  // sub_14080dbc0
    int GetGateOwner(int gate);       // sub_14080dba0
    ChangeQuestObject* FindObject(int id);         // sub_14006a7a0
    ChangeChara* FindChara(int team);              // sub_140813f80
    void SetFlag(int flag, int on);                // sub_140812590

    void FadeOut(const ChangeColor& color, float frames, int flags);  // sub_1408101d0
    void FadeIn(const ChangeColor& color, float frames, int flags);   // sub_140810240
    int IsFading();                                                    // sub_14080f270
    int IsRunning();                                                   // sub_14080f230
    void SetWait(float frames);                                        // sub_140812690
    void SetMode(int mode);                                            // sub_1408126b0

    unsigned char m_unknown000[0xc8];
    unsigned long long m_flagsc8;
    unsigned char m_unknown0d0[0x908 - 0xd0];
    struct ChangeQuestScript* m_script908;
    unsigned char m_unknown910[0x930 - 0x910];
    ChangeSession* m_session930;
    unsigned char m_unknown938[0x950 - 0x938];
    ChangeQuestBgm* m_bgm950;
    unsigned char m_unknown958[0x960 - 0x958];
    ChangeQuestMap* m_map960;
};
extern ChangeQuestSystem* g_1415681b8;

// GUESS: names. The fade colours (white, black).
extern unsigned int g_1414c1db8;
extern unsigned int g_1414c1dbc;

namespace Event {

// GUESS: an inlined helper. Seconds to frames, through 16.16 fixed point.
inline float SecondsToFrames(float seconds) {
    int fixed = static_cast<int>(Common::GetNominalFrameRate() * seconds * 65536.0f);
    return static_cast<float>(fixed & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(fixed >> 16);
}

}  // namespace Event
}  // namespace Quest
}  // namespace Game
}  // namespace XG
