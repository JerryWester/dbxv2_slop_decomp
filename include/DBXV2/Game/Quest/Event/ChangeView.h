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
    int IsLocked();                 // sub_1401ad5d0
    void Unlock();                  // sub_1401adae0
    void Lock(int force, int gate);  // sub_1401ad870
};
struct ChangeField {
    unsigned char m_unknown00000[0x1b4a8];
    ChangeGateLock m_lock1b4a8;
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
    virtual void vf63() = 0;
    virtual void Stop(int mode) = 0;  // [64]

    void SetSkill(int skill);    // sub_1400c4570
    void SetMotion(int motion);  // sub_1400c3be0
    int GetArea();               // sub_1400c95f0
    ChangeController* GetController();  // sub_1400c8bc0
    void SetPosition(const Eva::EmVector& pos, int mode);   // sub_1400d9290
    void SetDirection(const Eva::EmVector& dir, int mode);  // sub_1400d8e90
    void SetAngle(float angle, int mode);                   // sub_1400e7950
    void ResetAction();                                     // sub_1400da800

    unsigned char m_unknown0008[0x44 - 0x08];
    int m_player44;
    unsigned char m_unknown0048[0x11d0 - 0x48];
    ChangeMotion m_motion11d0;
    unsigned char m_unknown11d1[0x1288 - 0x11d1];
    int m_motionId1288;
    unsigned char m_unknown128c[0x15c0 - 0x128c];
    int m_state15c0;
    unsigned char m_unknown15c4[0x1fd0 - 0x15c4];
    ChangeGateLink m_gate1fd0;
};

struct ChangeBattleSystem {
    int IsPaused();              // sub_140156180
    int IsVersus();              // sub_140155f70
    int GetTeam(int player);     // sub_140155020
    void StartWarp();            // sub_140156ee0

    unsigned char m_unknown0000[0x3a58];
    ChangeChara* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    ChangeField* m_field4a58;
    unsigned char m_unknown4a60[0x4a68 - 0x4a60];
    ChangeArea* m_area4a68;
    unsigned char m_unknown4a70[0x6f20 - 0x4a70];
    int m_stage6f20;
    int m_area6f24;
    unsigned char m_unknown6f28[0x6f38 - 0x6f28];
    ChangeStageGates m_gates6f38;
    unsigned char m_unknown6f39[0xd190 - 0x6f39];
    ChangeWarp m_warpsd190[14];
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
};
struct ChangeStageList {
    const short* GetStages();  // sub_1407fc250: 16 stage ids
};
struct ChangeQuestBgm {
    void Stop();  // sub_14081a7c0
};

struct ChangeQuestSystem {
    ChangeStageList* GetStageList();  // sub_14080dbc0
    int GetGateOwner(int gate);       // sub_14080dba0

    void FadeOut(const ChangeColor& color, float frames, int flags);  // sub_1408101d0
    void FadeIn(const ChangeColor& color, float frames, int flags);   // sub_140810240
    int IsFading();                                                    // sub_14080f270
    int IsRunning();                                                   // sub_14080f230
    void SetWait(float frames);                                        // sub_140812690
    void SetMode(int mode);                                            // sub_1408126b0

    unsigned char m_unknown000[0x930];
    ChangeSession* m_session930;
    unsigned char m_unknown938[0x950 - 0x938];
    ChangeQuestBgm* m_bgm950;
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
