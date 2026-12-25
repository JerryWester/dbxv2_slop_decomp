#pragma once
// What the commands of the quest scripts see of the battle and quest systems.
// The names are guesses; only the members that the commands touch are here.
#include "Game/Battle/HudCockpit.h"
#include "Game/Battle/StageGateTable.h"
#include "Game/Common/Chara.h"
#include "Game/Common/ScrFade.h"
#include "Game/Demo/MainSystem.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Quest/AreaChange.h"
#include "Game/Quest/Cast/CastViews.h"
#include "Game/Quest/QuestCommands.h"
#include "Game/Quest/Style/StyleHypnoBattle.h"
#include "Game/Quest/Style/StyleShenronBattle.h"
#include "XG/Monitor.h"

int nt_training_qol_140092050(const void* local);  // 0x140092050: the slot of the local player

namespace XG {
namespace Game {
namespace Common {
float GetFrameDelta();
float GetNominalFrameDelta();
float GetRenderFrameRate();
int GetFirstSkillId(int category);
extern ScrFade* g_141568230;
}  // namespace Common
namespace Demo {
extern MainSystem* g_1415681e0;
}  // namespace Demo

namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float maximum, int attack_ms, int bypass, int flags);
int PlayExistingCue(int bank, int cue, void* handle, int tag, void* source, void* velocity, void* listener,
                    void* forward, float maximum, int attack_ms, int bypass, int block);  // 0x1403639f0
}  // namespace Sound

namespace Battle {
struct MobPartRow;
}  // namespace Battle
namespace Vfx {
class IVfxOwner;
}  // namespace Vfx

namespace Quest {

class EventDemo;
class QuestBGM;
using Cast::EventCast;

void xv2p_DprintfPatched2(const char* format, ...);  // debug print

struct CommandMobBody {
    virtual void vf00(), vf01(), vf02(), vf03(), vf04(), vf05(), vf06(), vf07();
    virtual void vf08(), vf09(), vf10(), vf11(), vf12(), vf13(), vf14(), vf15();
    virtual void vf16(), vf17(), vf18(), vf19(), vf20(), vf21(), vf22(), vf23();
    virtual void vf24(), vf25(), vf26(), vf27(), vf28(), vf29(), vf30(), vf31();
    virtual int GetRace();  // [32]
};
struct CommandBcs {
    unsigned char m_unknown00[0x2d];
    signed char m_sex2d;
};

// What a fighter's AI is told to do; copied as a whole. GUESS: name.
struct CommandAIRule {
    CommandAIRule(const CommandAIRule& other);             // 0x14006ed90
    ~CommandAIRule();                                      // inline in the game: two trees and a list
    CommandAIRule& operator=(const CommandAIRule& other);  // 0x140081870

    unsigned char m_unknown00[0xc0];
    int m_valuec0;
    short m_valuec4;
    short m_valuec6;
    unsigned char m_unknownc8[0x240 - 0xc8];  // GUESS: the end
};
struct CommandAI {
    void SetGoal(int kind, int a, int b, float x, float y, float z);  // 0x1400700e0

    unsigned char m_unknown00[0x20];
    union {
        CommandAIRule m_rule20;
        struct {
            unsigned char m_unknown20[0x128 - 0x20];
            int m_value128;  // GUESS: keeps the target
        };
    };
};
struct CommandTargets {
    int GetKind();  // 0x14010f130
    void Clear();  // 0x140110e60
};
struct CommandMobObjectA00 {
    void Func102810();  // 0x140102810
    unsigned char m_unknown00[0xc];
    int m_value0c;
};
struct CommandMobObject11A8 {
    void Func11CCB0();  // 0x14011ccb0
};

struct CommandMobAction {
    const Battle::MobPartRow* GetActiveSkillData() const;  // 0x1400eea10
};

// Battle::Mob. Its own header keeps most of these private.
struct CommandMob {
    const CommandBcs* GetBcs() const;  // 0x1400c8290
    int GetSkillType() const;          // 0x1400c87a0
    int GetRunningSkillIndex() const;  // 0x1400c87f0
    int GetFormKind() const;           // 0x1400c8bb0
    void PlayAction(int action);       // 0x1400c3be0
    void ChangeState(int state);       // 0x1400c4570
    void Func0C7F90(int id, int a);    // 0x1400c7f90
    void Func0D6F60();                 // 0x1400d6f60
    void SetControl(int enable);       // 0x1400d9990
    void SetYaw(float yaw, int at_once);  // 0x1400d8ef0
    void SetValue6630(int value);      // 0x1400d9dd0
    void StartForm(int part, int show_aura, int kind, int a, int b, int c, float seconds);  // 0x1400ca320
    // Only for fighters of the kind 3.
    void sub_1400bb0d0(float value, int a);
    void sub_1400bb160(float value);
    void sub_1400bb170(float r, float g, float b, float d, float e, float f, float h, float i, float j, float k,
                       float l);
    void sub_1400bb280();

    void ClearTarget() {
        m_targetKind2134 = -1;
        m_target2020 = nullptr;
        m_value2028 = 0;
    }
    // The one it aims at.
    CommandMob* GetTarget() const { return m_targetKind2134 <= 1 ? m_target2020 : nullptr; }

    unsigned char m_unknown0000[0x40];
    int m_kind40;
    int m_index44;
    unsigned char m_unknown0048[0x58 - 0x48];
    unsigned int m_flags58;
    unsigned char m_unknown005c[0x68 - 0x5c];
    unsigned int m_flags68;
    unsigned char m_unknown006c[0x78 - 0x6c];
    unsigned int m_flags78;
    unsigned char m_unknown007c[0xb0 - 0x7c];
    unsigned int m_flagsb0;
    unsigned char m_unknown00b4[0xbc - 0xb4];
    int m_charabc;  // for GetCharacterCode
    unsigned char m_unknown00c0[0x4d8 - 0xc0];
    CommandMobBody* m_body4d8;
    unsigned char m_unknown04e0[0xa00 - 0x4e0];
    CommandMobObjectA00* m_objecta00;
    unsigned char m_unknown0a08[0x11a0 - 0xa08];
    CommandAI* m_ai11a0;
    CommandMobObject11A8* m_object11a8;
    unsigned char m_unknown11b0[0x11d0 - 0x11b0];
    CommandMobAction m_action11d0;
    unsigned char m_unknown11d1[0x1cb0 - 0x11d1];
    float m_yaw1cb0;
    unsigned char m_unknown1cb4[0x1fd0 - 0x1cb4];
    CommandTargets m_targets1fd0;
    unsigned char m_unknown1fd1[0x2020 - 0x1fd1];
    CommandMob* m_target2020;
    int m_value2028;
    unsigned char m_unknown202c[0x2134 - 0x202c];
    unsigned int m_targetKind2134;
    unsigned char m_unknown2138[0x2300 - 0x2138];
    int m_cast2300;
};

struct CommandBattleTime {
    float GetLimit() const;    // 0x14017aa90
    float GetElapsed() const;  // 0x14017aaa0
    void SetElapsed(float seconds);  // 0x14017ab10
    void AddTime(float seconds);     // 0x14017aa50
    unsigned char m_unknown00[0x7c - 0x58];
};
struct CommandBall {
    unsigned char m_unknown00[8];
    int m_holder08;
};
struct CommandBalls {
    CommandBall* Get(unsigned int index);  // 0x1401f3ba0
};
struct CommandPair {
    int m_type00;
    int m_number04;
};
struct CommandBattleState {
    int GetPhase();       // 0x140181ba0
    int AreFilesReady();  // 0x140182590
    void sub_140182b70(const char* text);
    int sub_140181aa0();
    void sub_140183fe0(int value);

    unsigned char m_unknown00[0x24];
    int m_value24;
    unsigned char m_unknown28[0x34 - 0x28];
    int m_value34;
    unsigned char m_unknown38[0x9c - 0x38];
    int m_pairCount9c;
    CommandPair m_pairsa0[(0x310 - 0xa0) / 8];  // GUESS: how many
    int m_value310;
    int m_value314;
};
// Missions of the two sides, looked up by name (char[12]). GUESS: sides.
struct CommandCrystalMissions {
    void sub_1401a55c0(int side, int kind, const char* name);  // adds
    void sub_1401a5680(int side, int kind, const char* name);  // removes
};
struct CommandCrystals {
    int GetValue(int item);  // 0x1401a1e80
    void sub_1401a0a80(int player, int value, int kind, int is_added, signed char a, signed char b);

    unsigned char m_unknown0000[0x1cd0];
    CommandCrystalMissions m_missions1cd0;
};
struct CommandCombinations {
    void BreakAll(int hit);  // 0x14014c030
};
struct CommandBattlePart {
    void sub_14016e2e0(int value);
};
struct CommandInput {
    int GetKind(int which);                // 0x14007d6e0
    int Test(int first, int second, int third);  // 0x140101360
    void sub_1401014d0(int value);
};

// The battle system (dat_1415681c0).
struct CommandBattle {
    void SetChangeKind(int kind);        // 0x14016a070, reaches the save data: not read
    int IsGbb();                         // 0x140155f70
    int IsSameSide(int first, int second);  // 0x140156480
    CommandMob* GetLocalMob();           // 0x14014d100
    void SetFlag14Off(int is_off);       // 0x140157d00
    void SwapBodies(int first, int second);  // 0x140153970
    void ShowNotice(int index, int before, int value);  // 0x140156ca0
    void StartBgm(int list, int stop, int mode);        // 0x1401569c0

    CommandMob* GetPlayer(int index) { return static_cast<unsigned int>(index) < 14 ? m_players3a58[index] : nullptr; }
    CommandMob* GetLocalPlayer() { return GetPlayer(nt_training_qol_140092050(m_local7c)); }

    unsigned char m_unknown0000[0x58];
    CommandBattleTime m_time58;
    unsigned char m_local7c[0x3a58 - 0x7c];
    CommandMob* m_players3a58[14];
    unsigned char m_unknown3ac8[0x3bb0 - 0x3ac8];
    CommandInput* m_input3bb0;
    unsigned char m_unknown3bb8[0x4a58 - 0x3bb8];
    Battle::HudCockpit* m_hud4a58;
    unsigned char m_unknown4a60[0x4a70 - 0x4a60];
    CommandBalls* m_balls4a70;
    unsigned char m_unknown4a78[0x4a80 - 0x4a78];
    CommandBattleState* m_state4a80;
    unsigned char m_unknown4a88[0x4dc8 - 0x4a88];
    CommandCombinations m_combinations4dc8;
    unsigned char m_unknown4dc9[0x4ef0 - 0x4dc9];
    CommandBattlePart m_part4ef0;
    unsigned char m_unknown4ef1[0x6f20 - 0x4ef1];
    int m_stage6f20;     // the present stage
    int m_previous6f24;  // the one before
    int m_isChanging6f28;
    unsigned char m_unknown6f2c[0x6f38 - 0x6f2c];
    Battle::StageGateTable m_gates6f38;
    unsigned char m_unknowncba0[0xd5e0 - 0xcba0];
    CommandCrystals m_crystalsd5e0;
};
extern CommandBattle* g_1415681c0;

// What is told to the other players about an event; opaque beyond that.
struct CommandNotice {
    CommandNotice() : m_value10(-1), m_value14(0), m_value18(0) {}

    int m_script00;
    int m_value04;
    int m_index08;
    short m_kind0c;
    short m_pad0e;
    int m_value10;
    int m_value14;
    int m_value18;
};
struct CommandFlow {
    int GetCount();  // 0x140805db0
    int sub_1408064f0();
    int sub_140806580();
    int sub_1408066b0(int flags, int a);  // whether all players are ready. GUESS
    void sub_140806f80(const CommandNotice* notice);  // the other players: not read
};
struct CommandBattleTalk {
    void sub_1407b7940(int value);
};
struct CommandCommonTalk {
    void SayRandom(int line, int a, int b);  // 0x1407ba490, a remark of any speaker
    void Say(CommandMob* mob, int situation, int value30, int value28, int value50);  // 0x1407bac00
    void Set(int chara, int costume, int player, int line, int value, int value2);  // 0x1407b89a0
};
struct CommandSpeaker {
    CommandSpeaker() : m_chara00(-1), m_costume04(-1), m_value08(-1) {}
    int m_chara00;
    int m_costume04;
    int m_value08;
};
// Quest::QuestDialogueTalk.
struct CommandGroupTalk {
    enum { kFlag_AnyFace = 1, kFlag_AllKinds = 2 };
    // Marks the exchange of these three as done, so that it does not come.
    void AddUsed(const CommandSpeaker* group, int kind, int flags);  // 0x1407bb750
};
struct CommandTalk {
    CommandGroupTalk* GetGroupTalk();  // 0x1402b4d10, folded
    void Stop();                    // 0x140803b20
    CommandCommonTalk* GetCommonTalk();  // 0x140022660, folded
    int IsFinished(int talk);      // 0x140803ca0
    int IsChoiceMade(int talk);    // 0x140803db0
    int IsVoiceFinished(int line);  // 0x140803e40
    void PlayStockLine(int line);   // 0x1408043d0
    CommandBattleTalk* GetBattleTalk();        // 0x140804860
};
struct CommandObjects {
    int GetCount();  // 0x1408010f0
    int sub_140800c30(int id);
};
struct CommandObjectList {
    void sub_140801bb0(int id, const char* text);
};
struct CommandCasts : Cast::CastList {
    void SetStage(int from, int to);        // 0x1407e42a0
    EventCast* GetMob(unsigned int index);  // 0x1407e3000
    unsigned int GetMobCount();             // 0x1407e3080
    EventCast* GetCast3(unsigned int index);  // 0x1407e3190, a list between GetCast and GetMob
    unsigned int GetCast3Count();             // 0x1407e3210
    EventCast* sub_1407e32f0();
    void sub_1407e3e30(int value);
    void sub_1407e3fe0(int index, int value);
    void sub_1407e4000(int value);
};
struct CommandGiant {
    unsigned char m_unknown00[0x28];
    float m_ownLife28;
    float m_life2c;
};
struct CommandGiants {
    CommandGiant* GetErode();  // 0x1402510f0
    CommandGiant* GetRaid();   // 0x140361260
};
struct CommandLock {
    explicit CommandLock(XG::Monitor& monitor) : m_monitor(monitor) { m_monitor.Lock(); }
    ~CommandLock() { m_monitor.Unlock(); }
    XG::Monitor& m_monitor;
};
// The title texts of the HUD, +0x1b4a8.
struct CommandTitle {
    void Hide();           // 0x1401adaa0
    int IsRunning();       // 0x1401ad610
    void Show(int title);  // 0x1401ad7e0
    void Start(int title);  // 0x1401ada10
};
// What the parts of the HUD have in common, and parts without a class yet.
struct CommandHudPart {
    void SetFlag(int flag, int on);  // 0x14017ab30
    void sub_14007d6e0(int value);   // folded
    void HideText(int animate);      // 0x1401cbfc0
    void ShowText(std::wstring text);  // 0x1401cc100
    void sub_1401b2c70();
    void sub_1401b28c0(int value);
    void sub_1401c06e0();
    void sub_1401e0a00();
    void sub_140248170(int value);
    void sub_140248360(int value);
    void sub_1402487a0();
    void sub_1402487f0(int index, float value);
    void sub_140248b50();
};
struct CommandHud {
    void ShowAddedTime(int seconds);  // 0x1401b8da0
};
CommandHudPart* sub_1401b4e20(Battle::HudCockpit* hud, int index);
std::wstring ToWide(const char* text);                                              // 0x14013c5c0
int FormatText(wchar_t* buffer, unsigned __int64 size, const wchar_t* format, ...);  // 0x1401be840
const wchar_t* GetMissionText(int index);                                           // 0x140815b00

struct CommandPlayer {
    ~CommandPlayer();  // 0x14007a9c0
    static void operator delete(void* p) { XG::HeapFree(p); }

    int sub_14007ab30();
    void sub_14007ab40();
    void sub_14007abf0();
};
struct CommandStyle {
    int IsRunning();  // 0x14081e530
    void Start(int a, int b, int c, int d, EventCommandWork* work);  // 0x14081e550
    int GetStage();   // 0x14017aae0, folded: the stage of the boss
    EventCast* FindGuard(int stage);  // 0x14081da10
};
struct CommandNpc {
    void SetCastValue(int value);  // 0x1407c2910
};
// Slot 38 of EventCast, which has int there.
struct CommandCastNpc {
    virtual void vf00(), vf01(), vf02(), vf03(), vf04(), vf05(), vf06(), vf07();
    virtual void vf08(), vf09(), vf10(), vf11(), vf12(), vf13(), vf14(), vf15();
    virtual void vf16(), vf17(), vf18(), vf19(), vf20(), vf21(), vf22(), vf23();
    virtual void vf24(), vf25(), vf26(), vf27(), vf28(), vf29(), vf30(), vf31();
    virtual void vf32(), vf33(), vf34(), vf35(), vf36(), vf37();
    virtual CommandNpc* GetNpc();
};
// The net service, only as a table of slots.
struct CommandNet {
    virtual void vf00(), vf01(), vf02(), vf03(), vf04(), vf05(), vf06(), vf07();
    virtual void vf08(), vf09(), vf10(), vf11(), vf12(), vf13(), vf14(), vf15();
    virtual void vf16(), vf17(), vf18(), vf19(), vf20(), vf21(), vf22(), vf23();
    virtual void vf24(), vf25(), vf26(), vf27(), vf28(), vf29(), vf30(), vf31();
    virtual void vf32(), vf33(), vf34(), vf35(), vf36(), vf37(), vf38(), vf39();
    virtual void vf40(), vf41(), vf42(), vf43(), vf44(), vf45(), vf46(), vf47();
    virtual void vf48(), vf49(), vf50(), vf51(), vf52(), vf53(), vf54(), vf55();
    virtual void vf56(), vf57(), vf58(), vf59(), vf60(), vf61(), vf62(), vf63();
    virtual void vf64(), vf65(), vf66(), vf67(), vf68();
    virtual int vf69(int arg);
    virtual void vf70(int arg, float seconds);
};
int sub_14076b3f0();
CommandNet* sub_14076ac50();
struct CommandRefresher {
    void sub_140063ce0(int a, int b);
    void sub_140066310();
};
CommandRefresher* sub_140064940();

struct CommandAsync : XG::Monitor {
    void* m_handle28;  // the sound player of the music
    bool m_isWaiting30;
    bool m_isDone31;
};
struct CommandLists {
    int m_kind00;
    int m_value04;
    std::vector<CommandPair> m_first08;
    std::vector<CommandPair> m_second20;
};
// The category of a quest (QuestCateInterface): bits that say what became of the
// large shot of the boss, see QuestCateInterface::BossState.
struct CommandCate {
    void* m_vtable00;
    unsigned int m_isShotOut08 : 1;       // the shot is or was active in this skill
    unsigned int m_isHitByShot08 : 1;     // a large shot has hit the boss, it falls
    unsigned int m_isShotOver08 : 1;      // the shot is no longer active
    unsigned int m_isShotUnbroken08 : 1;  // and its HP are not below 0
    int : 0;
    unsigned int m_wasShotOut0c : 1;      // the same bits before
    unsigned int m_wasHitByShot0c : 1;
    unsigned int m_wasShotOver0c : 1;
    unsigned int m_wasShotUnbroken0c : 1;
};
// The same place in the style (QuestStyleInterface). Seen in StyleRisanBattle,
// styles 4 and 5. GUESS: what the bits mean.
struct CommandStyleFlags {
    void* m_vtable00;
    unsigned int m_isActive08 : 1;   // the fight on several stages has begun
    unsigned int m_isRunning08 : 1;  // an action of the script waits until this is off
    unsigned int m_unknown08 : 1;
    unsigned int m_hasGuards08 : 1;  // without it the boss is as weak as with all fighters on its stage
    int : 0;
    unsigned int m_unknown0c : 3;    // the same bits before
    unsigned int m_hadGuards0c : 1;
};
// Style::StyleShenronBattle with its private members.
struct CommandShenron {
    int GetErodeState();  // 0x140821330
    void SetMode(int mode);             // 0x140821280
    void StartErode(int a, int b, int c, float ratio, const QuestArg* rest);  // 0x140821290
    void Count();                       // 0x140821370
    void ShowErode(int is_shown);       // 0x1408213e0
    void SetPhase(int kind, int phase);  // 0x140821490

    unsigned char m_unknown00[0x10];
    int m_mode10;
    int m_count14;
};

// The quest system (dat_1415681b8).
struct CommandQuest {
    CommandAsync* GetAsync();                             // 0x14080dbe0
    CommandLists* GetLists();                             // 0x14080e010
    int Test42(int first, int second, int third);         // 0x14080eec0
    int IsLeader();                                       // 0x14080ef20
    void SetFlag(unsigned __int64 flag, int on);          // 0x140812590
    EventCast* FindCast(int index);                       // 0x14006a7a0, the same as GetCast
    int sub_140053600();
    int sub_1400d03b0();  // folded; whether this is a quest of the style with the eroded dragon. GUESS
    void sub_14080bb20(int id);
    void sub_1408138c0(int id);
    void sub_1408138a0();
    void sub_1408123f0();
    int sub_14080f6b0(int stage, int a);
    void sub_140810000();
    void sub_140810eb0();
    int SetGate(int stage, int target, int open, int demo, int message);  // 0x140810c10
    void sub_140812670(int value);
    void sub_1408124c0(const char* name, int a, int kind, int b);  // reaches the save data: not read
    void* GetFighter(int player);                         // 0x140813f80
    int IsDemoRunning();                                  // 0x140155da0
    int GetStyleStage();                                  // 0x14080dfb0

    int GetKind() const { return m_kinda0 >= 0x13 ? 0x12 : m_kinda0; }
    int GetCastCount() { return m_casts960 != nullptr ? m_casts960->GetCount() : 0; }
    // The game has this expanded in most commands and also as a function, 0x14006a7a0.
    __forceinline EventCast* GetCast(int index) {
        if (m_casts960 != nullptr && index >= 0 && index < m_casts960->GetCount()) {
            return m_casts960->Get(index);
        }
        return nullptr;
    }
    EventCast* GetHost() {
        if (m_casts960 != nullptr) {
            return m_casts960->GetHost();
        }
        return nullptr;
    }
    int GetHostIndex() {
        EventCast* host = GetHost();
        return host != nullptr ? host->GetPlayerIndex() : -1;
    }
    // The three lists that condition 28 counts. Cast::CastList has the first one as GetCast.
    unsigned int GetSideCount() { return m_casts960 != nullptr ? m_casts960->GetCastCount() : 0; }
    EventCast* GetSideCast(unsigned int index) { return m_casts960 != nullptr ? m_casts960->GetCast(index) : nullptr; }
    unsigned int GetCast3Count() { return m_casts960 != nullptr ? m_casts960->GetCast3Count() : 0; }
    EventCast* GetCast3(unsigned int index) { return m_casts960 != nullptr ? m_casts960->GetCast3(index) : nullptr; }
    unsigned int GetMobCount() { return m_casts960 != nullptr ? m_casts960->GetMobCount() : 0; }
    EventCast* GetMob(unsigned int index) { return m_casts960 != nullptr ? m_casts960->GetMob(index) : nullptr; }
    int HasState(int bit) const { return static_cast<int>(m_flagsc8 >> bit) & 1; }
    int GetFlag(int index) { return static_cast<unsigned int>(index) <= 63 ? m_flags0d8[index] : 0; }
    int GetValue(int index) { return static_cast<unsigned int>(index) <= 127 ? m_values1d8[index] : 0; }
    int IsShenronStyle() { return m_stylea00 != nullptr && m_stylea00->GetType() == 6; }
    const CommandShenron* GetShenron() const { return m_shenrona18; }
    int GetErodeState() { return m_shenrona18 != nullptr ? m_shenrona18->GetErodeState() : -1; }

    unsigned char m_unknown000[0xa0];
    int m_kinda0;
    int m_valuea4;
    unsigned char m_unknown0a8[0xac - 0xa8];
    int m_partnerac;
    int m_valueb0;
    unsigned char m_unknown0b4[0xc8 - 0xb4];
    unsigned __int64 m_flagsc8;
    unsigned char m_unknown0d0[0xd8 - 0xd0];
    int m_flags0d8[64];
    int m_values1d8[128];
    unsigned char m_unknown3d8[0x3e8 - 0x3d8];
    int m_value3e8;
    unsigned char m_unknown3ec[0x468 - 0x3ec];
    const short* m_stages468;  // 16 of them, -1 for none; the first is where the quest starts. GUESS
    unsigned char m_unknown470[0x908 - 0x470];
    AreaChange* m_areaChange908;
    EventDemo* m_eventDemo910;
    CommandObjects* m_objects918;
    CommandObjectList* m_objectList920;
    unsigned char m_unknown928[0x930 - 0x928];
    CommandFlow* m_flow930;
    CommandGiants* m_giants938;
    CommandTalk* m_talk940;
    unsigned char m_unknown948[0x950 - 0x948];
    QuestBGM* m_bgm950;
    Vfx::IVfxOwner* m_vfxOwner958;
    CommandCasts* m_casts960;
    CommandCate* m_cate968;
    unsigned char m_unknown970[0xa00 - 0x970];
    QuestStyleInterface* m_stylea00;
    Style::StyleHypnoBattle* m_stylea08;
    CommandStyle* m_stylea10;
    CommandShenron* m_shenrona18;
};
extern CommandQuest* g_1415681b8;

// The kinds of quests with a boss for many players: HLQ, RBQ, PRB, PRD, RBD and GBB.
inline int IsBossKind(int kind) {
    switch (kind) {
    case 4:
    case 5:
    case 12:
    case 13:
    case 14:
    case 16:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 15:
    case 17:
    case 18:
        return 0;
    }
    return 0;
}

struct CommandStatsEntry {
    int m_value00;    // how often it was defeated, see 0x1407fa5d0
    int m_defeats04;
};
struct CommandStats {
    CommandStatsEntry* GetEntry(int player);  // 0x1407f9d20
    void sub_14041d400();
};
extern CommandStats* g_14157f958;

// An entry of the two lists of the results that condition 36 looks through.
struct CommandResultEntry {
    int m_type00;
    int m_id04;
    int m_count08;
    int m_unknown0c;
    int m_unknown10;
};
struct CommandResult {
    unsigned char m_unknown00[0xd0];
    std::vector<CommandResultEntry> m_first0d0;
    std::vector<CommandResultEntry> m_second0e8;
};
CommandResult* sub_14023fcd0();  // reaches the save data: not read

// Declared only.
void ScriptLog(QuestScript* script, int level, const char* format, ...);  // 0x1407efef0, empty in this version
unsigned int GetRandom(EventCommandWork* work, int index);                // 0x1407e94d0
int IsDialogOnline();                                                     // 0x140819690. GUESS
void sub_1407efff0(QuestScript* script, int value);                       // reaches the save data: not read
int IsTransformed(int chara, int form);                                   // 0x140816d60
EventCast* FindTeamCast(CommandMob* mob);                                 // 0x1408147f0
EventCast* GetPartner();                                                  // 0x140814720
int IsPartnerQuest();                                                     // 0x140817080
int IsPartner(int chara);                                                 // 0x1404c1840
int IsErodeQuest();                                                       // 0x140818c30
int IsRaidQuest();                                                        // 0x140818ca0
int IsGiant(int cast);                                                    // 0x140818a20
void SetHudParts(Battle::HudCockpit* hud, int parts);                     // 0x1401b4240; 0x5f all usual ones, 3 messages
int GetHudResult(Battle::HudCockpit* hud);                                // 0x1401b50d0
// The conditions with a function of their own, in QuestCommandConditions.cpp.
int TestCharaDefeats(QuestScript* script, EventContext* context);         // 0x1407f4af0
int TestTeamDefeats(QuestScript* script, EventContext* context);          // 0x1407f5340
int TestCastOnScreen(QuestScript* script, EventContext* context);         // 0x1407f5090
int TestCastStatus(QuestScript* script, EventContext* context);           // 0x1407f4c50
int TestCastsDefeats(QuestScript* script, EventContext* context);         // 0x1407f4770
// A line of dialogue: the table, the number of the line, how important it is,
// who speaks, how (talk state) and with which looks. -1: from the file.
void RequestTalk(int table, int talk, int priority, int chara, int state, int value, int wait, int costume, int face,
                 int cast, int value2);  // 0x140819930
int GetRemarkLine(int kind);  // 0x140814fd0, 18: all lines
void sub_1407efdb0(EventCast* cast, int on);
// The arguments of action 150 are packed.
struct HideArgs {
    unsigned char cast;
    unsigned char color[3];
    short value04;
    short value06;
    float values[6];
};
struct CommandVoices {
    int IsReady();  // 0x140172760
    void Load();    // 0x1401729b0
};
extern CommandVoices* g_14157fa70;
int GetOperand(int kind, int value);         // 0x1408165f0
void SetCastStat(int cast, int stat, int value, const char* text);  // 0x140819a90
void SetVar(EventVars* vars, int index, const char* text);          // 0x1407e9600
void OnMusicEvent(void* async);                                     // 0x1407e99d0
void SetPlayerCallback(void* player, void (*callback)(void*), void* object);  // 0x140363f80
int sub_140816c90();
int sub_140818590();
void sub_14082c650(const std::string& text);  // reaches the save data: not read
int GetQuestBgmBank();                                                    // 0x140816c20
int sub_140818df0(int flag);
int sub_140857960();              // reaches the save data: not read
int sub_140817650(int* value);    // reaches the save data: not read
void sub_1401b40d0(Battle::HudCockpit* hud);
void sub_140078380(CommandMob* mob, CommandMob* target, int arg);  // aims at the target
void RequestState(QuestScript* script, int state, int event);  // 0x1407efc70
const char* GetCastCode(int cast);       // 0x140815d10, "NULL" for none

// Actions with a function of their own that is not written yet.
int ChooseAllstarBuffs(QuestScript* script, EventContext* context);
int SetCastFighting(QuestScript* script, EventContext* context);
int MoveCastToPlace(QuestScript* script, EventContext* context);
int RemoveCast(QuestScript* script, EventContext* context);
int ExitWithDemo(QuestScript* script, EventContext* context);
int AllowSkill(QuestScript* script, EventContext* context);
int PlaceDragonBall(QuestScript* script, EventContext* context);
int PlayToolDemo(QuestScript* script, EventContext* context);
int ShowMapObject(QuestScript* script, EventContext* context);
int sub_1407f2c60(QuestScript* script, EventContext* context);  // reaches the save data: not read
int sub_1407f2df0(QuestScript* script, EventContext* context);
int sub_1407f3040(QuestScript* script, EventContext* context);
int sub_1407f3530(QuestScript* script, EventContext* context);
int PlayDemoOfCasts(QuestScript* script, EventContext* context);
int SetShenronPoints(QuestScript* script, EventContext* context);
int OpenTutorial(QuestScript* script, EventContext* context);
int RequestCastTalk(QuestScript* script, int a, int b, int c, int d);
int PowerUpWithDemo(QuestScript* script, EventContext* context, int a, int b, int c, int d);
int sub_1407f58e0(QuestScript* script, EventContext* context, int a, int b, int c, float d, int e);

// Actions with a function of their own, in QuestCommandParts.cpp.
int IsEventDemoBusy();                                                          // 0x1407efa60
int IsPlayerOnStage(QuestScript* script, int stage);                            // 0x1407efa10
void SayRemark(CommandQuest* quest, CommandMob* mob, int situation, int value30, int value28,
               int value50);                                                    // 0x1407efd30
int LoadDemo(QuestScript* script, EventContext* context);                       // 0x1407f1250
int StartDemo(QuestScript* script, EventContext* context);                      // 0x1407f1590
int FadePicture(QuestScript* script, EventContext* context, int is_in);         // 0x1407f1f30
int ChangeModelWithDemo(QuestScript* script, EventContext* context, int first_speaks);  // 0x1407f20b0
int PlayCastDemo(QuestScript* script, EventContext* context);                   // 0x1407f2410
int ShowTheme(QuestScript* script, EventContext* context);                      // 0x1407f2910
int AppearWithDemo(QuestScript* script, EventContext* context, int count);      // 0x1407f3fd0
int EndDemo(QuestScript* script, EventContext* context);                  // 0x1407f0f00
int ChangeStage(QuestScript* script, EventContext* context);              // 0x1407f0ac0
void FadeOutForChange(QuestScript* script, int kind, char* name, int hold, int value);  // 0x1407e9a10

}  // namespace Quest
}  // namespace Game
}  // namespace XG
