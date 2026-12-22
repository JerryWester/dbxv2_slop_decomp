#include "Game/Battle/Mob.h"
#include "Game/Battle/Command.h"
#include "Game/Battle/CPacketMobState.h"
#include "Game/Battle/CPacketMobStateDamageStats.h"
#include "Game/Battle/CPacketMobStateFinish.h"
#include "Game/Battle/CPacketMobStateDelta.h"
#include "Game/Battle/CPacketMobStateDokabaki.h"
#include "Game/Battle/CPacketMobStateJustGuard.h"
#include "Game/Battle/CPacketMobStateLite.h"
#include "Game/Battle/CPacketMobStatePlayerRaidHypnoDamageBreak.h"
#include "Game/Battle/CPacketMobStateResponce.h"
#include "Game/Battle/CPacketMobStateTimeStopDamage.h"
#include "Game/Battle/CPacketMobStatusUp.h"
#include "Game/Battle/CPacketSystemUlt.h"
#include "Game/Battle/MobActionVibration.h"
#include "Game/Battle/FpfFile.h"
#include "Game/Battle/FpfOperator.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/MobAction.h"
#include "Game/Battle/MobStateShareBase.h"
#include "Game/Battle/NeGbbCauseDamageStats.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Battle/FpfMath.h"
#include "Eva/Animation.h"
#include "Eva/EmModel.h"
#include "Eva/Skeleton.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/PortraitManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/System/RenderSettings.h"
#include "Game/System/UserLog.h"
#include "XG/DateTime.h"
#include <algorithm>
#include <cmath>
#include <cfloat>
#include <cstring>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {
namespace Battle {


class Mob;
// Camera request SetupState sends (0x4c bytes).
struct MobCameraItem {
    int m_value00;
    int m_value04;
    unsigned short m_kind08;  // +0x08
    unsigned short m_value0a;
    int m_value0c;
    int m_value10;
    int m_value14;
    int m_value18;
    int m_value1c;
    int m_value20;
    int m_value24;
    int m_value28;
    int m_value2c;
    int m_value30;
    int m_value34;
    int m_value38;
    int m_value3c;
    int m_value40;
    int m_value44;
    unsigned short m_value48;
    unsigned short m_flags4a;  // +0x4a
    MobCameraItem() { std::memset(this, 0, sizeof(*this)); }
};
struct MobGateCamera {
    int Func098F60(int kind);  // sub_140098f60
    int CanPlay(int kind) {
        if (Func098F60(kind) == 0) {
            return 0;
        }
        return m_value360 != 0 ? 1 : 0;
    }
    unsigned char m_pad000[0x360];
    int m_value360;  // +0x360
};
struct MobModeGate {
    int IsBlocked();                    // sub_1400b9180
    float Func0B9160();                 // sub_1400b9160
    int Func0B9260(int arg);            // sub_1400b9260
    int Func0B9230();                   // sub_1400b9230
    void* Func0B90A0(unsigned int screen);  // sub_1400b90a0
    int Func0B9400();                   // sub_1400b9400
    int Func0B9360();                   // sub_1400b9360
    void Func0B8CB0(int index);         // sub_1400b8cb0
    Mob* Func0B9210();                  // sub_1400b9210
    int Func0B93E0(Mob* mob);           // sub_1400b93e0
    struct MobGateCamera* GetCamera(int screen);  // sub_1400b9ec0
    int IsPlaying(int kind);            // sub_1400b9380 (GUESS: name)
    void Play(const struct MobCameraItem* item, Mob* mob);  // sub_1400b8bb0 (GUESS: name)
    void Func0B8C70(int arg, const int* mask);  // sub_1400b8c70
    void Func0B8D40();                  // sub_1400b8d40
    Mob* GetScreenMob(unsigned int screen);  // sub_1400b9120 (GUESS: name)
    int IsWatching(Mob* mob);           // sub_1400b9420 (GUESS: name)
    void Shake(int kind, float seconds, Mob* mob);  // sub_1400b9960 (GUESS: name)
    void SetTarget(Mob* mob);           // sub_1400b8ca0
    void Func0B95A0();                  // sub_1400b95a0
    void Func0B9510();                  // sub_1400b9510
};
}  // namespace Battle
}  // namespace Game
}  // namespace XG

extern XG::Game::Battle::MobModeGate* g_mob_mode_gate;  // dat_14157f168
extern std::vector<XG::Game::Battle::PhysWorldEntry*> g_phys_worlds;  // dat_141587a58
extern int g_mob_skill_bac_bases[9];  // dat_14157f99c, first BAC id of each equipped skill slot

struct MobGlobalRates {
    unsigned char m_pad00[0x24];
    float m_maxStamina24;  // +0x24
    unsigned char m_pad28[0x84];
    float m_rateac;  // +0xac (vf28/vf29)
    unsigned char m_padb0[0x3c];
    float m_breakRateec;  // +0xec, length of the stamina break at the most stamina
};
struct MobGlobalRateHolder {
    const MobGlobalRates* Get();  // sub_1402f5220 (GUESS: name)
};
extern MobGlobalRateHolder* g_mob_rate_holder;  // dat_141568320

// Battle system at dat_1415681c0; only the fields used by Mob are named.
struct MobBattlePlayer {
    unsigned char m_pad000[0xf8];
    int m_side0f8;  // +0x0f8
    unsigned char m_pad0fc[0x98];
    int m_chara194;  // +0x194; 0x340 disables the vf79 damage boost
    unsigned char m_pad198[0x58];
};
struct MobBattleObj4A80 {
    int Func182870();  // sub_140182870
    // Where the scene makes a fighter look (GUESS: names).
    int HasLook(int index);           // sub_140182610
    unsigned int GetLookFlags(int index);  // sub_140181ab0
    XG::Eva::EmVector GetLookPos(int index);  // sub_140181ad0
    float GetLookWeight(int index);   // sub_140181b10
    unsigned char m_pad000[0x34];
    int m_kind34;             // +0x034
    unsigned char m_pad038[0x6b0];
    unsigned char m_flag6e8;  // +0x6e8
};
// Battle subsystem at dat_1415681c0 +0xd5e0 (GUESS: names).
struct MobBattleSubD5E0 {
    void Func1A2DA0(int index, int mob_index, int kind);    // sub_1401a2da0
    void Func1A0FC0(int mob_index, int index, int* values);  // sub_1401a0fc0
    int Func1A2660(int form);       // sub_1401a2660
    int Func1A24B0(int mob_index, int slot);  // sub_1401a24b0
    int Func1A27C0(int index);      // sub_1401a27c0
    int Func1A1530(int index);      // sub_1401a1530
    void Func1A3160(XG::Game::Battle::Mob* mob);  // sub_1401a3160
    void Func1A0EB0(int mob_index);  // sub_1401a0eb0
};
struct MobLocalPlayers {
    int Func92050();  // nt_training_qol_140092050
    int Func092930(int index);  // sub_140092930
    int Func928F0();  // sub_1400928f0
    int Func0928D0();  // sub_1400928d0
    int Func092800();  // sub_140092800
    int Func092960();  // folded, 0x140092960 (+0x40)
    int Func0433E0();  // folded, 0x1400433e0
};
struct MobKoCounter {
    void Func17AA60(int side);  // sub_14017aa60
    int Func0431E0();           // folded with CAccount::IsFlag14 (0x1400431e0)
};
struct MobStageGates {
    int Find(XG::Game::Battle::Mob* mob, int arg);  // sub_14014db10 (GUESS: name)
    void Func14EB00(int index, int arg);  // sub_14014eb00
};
struct MobStageMarker {
    unsigned char m_pad00[0x28];
    std::string m_name28;
};
struct MobStageMarkers {
    const MobStageMarker* GetMarker(int index);  // sub_140345d00
};

// Team attacks of the battle system (GUESS: names).
struct MobTagTeams {
    int IsBusy(int index);  // sub_14014fc40
};
struct MobTagRequests {
    int Request(int index);  // sub_14017b280
};

struct MobGoalObj {
    unsigned char m_pad00000[0x1ba70];
    struct { void Func1E1780(int mob_index); } m_sub1ba70;  // sub_1401e1780
};
struct MobBattleObj4A70 {
    void Func1F3950(int mob_index, int arg2, int arg3);  // sub_1401f3950
};
// Marker of the way to the goal of the stage, battle system +0x4a58 -> +0x1fd90 (GUESS: names).
struct MobGoalMarker {
    void Show(int goal);                    // sub_1401b1b50
    void ShowFor(int goal, int stage);      // sub_1401b1cf0
    void Hide();                            // sub_1401aec80
    void SetPos(const XG::Eva::EmVector* pos);  // sub_140077f80
};
struct MobGoal {
    unsigned char m_pad000[0x928];
    int m_stage928;
    int m_goal92c;  // -1 for none
};
struct MobGate {
    unsigned char m_pad00[0x18];
    int m_stage18;
};
struct MobGates {
    MobGate* Find(int stage, const char* name);  // StageGtFindGateByName, 0x14014afc0
};
// What a fighter rides or drives, battle system +0xd140 by index (GUESS: names).
class MobRide {
public:
#define XG_MOB_RIDE_SLOT(n) virtual void vf##n();
    XG_MOB_RIDE_SLOT(00) XG_MOB_RIDE_SLOT(01) XG_MOB_RIDE_SLOT(02) XG_MOB_RIDE_SLOT(03) XG_MOB_RIDE_SLOT(04)
    XG_MOB_RIDE_SLOT(05) XG_MOB_RIDE_SLOT(06) XG_MOB_RIDE_SLOT(07) XG_MOB_RIDE_SLOT(08) XG_MOB_RIDE_SLOT(09)
    XG_MOB_RIDE_SLOT(10) XG_MOB_RIDE_SLOT(11) XG_MOB_RIDE_SLOT(12) XG_MOB_RIDE_SLOT(13)
    virtual int vf14();
    XG_MOB_RIDE_SLOT(15) XG_MOB_RIDE_SLOT(16) XG_MOB_RIDE_SLOT(17) XG_MOB_RIDE_SLOT(18) XG_MOB_RIDE_SLOT(19)
    XG_MOB_RIDE_SLOT(20) XG_MOB_RIDE_SLOT(21) XG_MOB_RIDE_SLOT(22) XG_MOB_RIDE_SLOT(23) XG_MOB_RIDE_SLOT(24)
    XG_MOB_RIDE_SLOT(25) XG_MOB_RIDE_SLOT(26) XG_MOB_RIDE_SLOT(27)
#undef XG_MOB_RIDE_SLOT
    virtual float vf28();
};

struct MobBattleSys {
    MobRide* GetRide(int index) { return reinterpret_cast<MobRide**>(reinterpret_cast<unsigned char*>(this) + 0xd140)[index]; }
    MobGates* GetGates() { return reinterpret_cast<MobGates*>(reinterpret_cast<unsigned char*>(this) + 0x6f38); }
    MobGoal* GetGoal() { return *reinterpret_cast<MobGoal**>(reinterpret_cast<unsigned char*>(this) + 0x4a68); }
    MobGoalObj* GetGoalObj() { return *reinterpret_cast<MobGoalObj**>(reinterpret_cast<unsigned char*>(this) + 0x4a58); }
    MobBattleObj4A70* GetObj4A70() {
        return *reinterpret_cast<MobBattleObj4A70**>(reinterpret_cast<unsigned char*>(this) + 0x4a70);
    }
    MobGoalMarker* GetGoalMarker() {
        return reinterpret_cast<MobGoalMarker*>(*reinterpret_cast<unsigned char**>(reinterpret_cast<unsigned char*>(this) + 0x4a58) + 0x1fd90);
    }
    int GetStageOf(int index);                    // sub_140155020 (GUESS: name)
    std::map<int, XG::Game::Battle::MobCharacterFiles*>& GetFileSets(int index) {
        return reinterpret_cast<std::map<int, XG::Game::Battle::MobCharacterFiles*>*>(m_pad0000 + 0x3978)[index];
    }
    void Func157C90(int index, int slot, int value);  // sub_140157c90
    void Func157C60(int index, int slot, int value);  // sub_140157c60
    void Func16BA60(int index);                       // sub_14016ba60
    XG::Game::Battle::MobPlayerSetup* GetSetup(int index) {
        return reinterpret_cast<XG::Game::Battle::MobPlayerSetup*>(reinterpret_cast<unsigned char*>(this) + 0xe0) + index;
    }
    XG::Game::Battle::MobPlayerSetup* GetSetupOf(unsigned int index) {
        return reinterpret_cast<XG::Game::Battle::MobPlayerSetup*>(reinterpret_cast<unsigned char*>(this) + 0xe0) + index;
    }
    XG::Game::Battle::MobCharacterFiles* GetFormFiles(int index, int which);  // sub_1400e2f20 (GUESS: name)
    int Func156480(int index1, int index2);       // sub_140156480
    int Func155EC0();                             // nt_training_qol_140155EC0
    MobTagTeams* GetTagTeams() { return reinterpret_cast<MobTagTeams*>(reinterpret_cast<unsigned char*>(this) + 0x4d78); }
    MobTagRequests* GetTagRequests() { return reinterpret_cast<MobTagRequests*>(reinterpret_cast<unsigned char*>(this) + 0x4c80); }
    XG::Game::Battle::Mob* GetLocalMob() { return GetMob(GetLocalPlayers()->Func92050()); }
    // Per-player records (0x1f0 bytes each), indexed by Mob::m_index44.
    MobBattlePlayer* GetPlayer(unsigned int index) {
        return reinterpret_cast<MobBattlePlayer*>(this) + index;
    }
    MobBattlePlayer* GetPlayerSigned(int index) {
        return reinterpret_cast<MobBattlePlayer*>(this) + index;
    }
    XG::Game::Battle::Mob* GetMob(int index) {
        return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr;
    }
    void Unlink(int index1, int index2);  // sub_140153970 (GUESS: name)
    // Index of the local player's mob (nt_training_qol_140092050).
    MobLocalPlayers* GetLocalPlayers() {
        return reinterpret_cast<MobLocalPlayers*>(reinterpret_cast<unsigned char*>(this) + 0x7c);
    }
    MobKoCounter* GetKoCounter() {
        return reinterpret_cast<MobKoCounter*>(reinterpret_cast<unsigned char*>(this) + 0x58);
    }
    int IsLocalPlayer(int index) { return GetLocalPlayers()->Func92050() == index; }
    int IsGbbMode();             // xv2p_ProtectIsGbbMode
    int Func155E40();            // sub_140155e40
    int Func156120(XG::Game::Battle::Mob* mob);   // sub_140156120
    void Func156D30(XG::Game::Battle::Mob* mob);  // sub_140156d30
    void SetFlag2000Off(int off);                 // sub_140157cc0 (GUESS: name)
    int Func169CB0(int index);                    // sub_140169cb0
    int Func169CF0(int index);                    // sub_140169cf0
    unsigned int GetFlags24() const { return *reinterpret_cast<const unsigned int*>(m_pad0000 + 0x24); }
    unsigned char m_pad0000[0x3a58];
    XG::Game::Battle::Mob* m_mobs3a58[14];  // +0x3a58
    unsigned char m_pad3ac8[0xfb8];
    MobBattleObj4A80* m_obj4a80;  // +0x4a80
    unsigned char m_pad4a88[0x24a0];
    int m_value6f28;  // +0x6f28; vf19 resets the body only while it is 0
    unsigned char m_pad6f2c[0x661c];
    struct { unsigned char m_pad00[0xf8]; int m_valuef8; }* m_objd548;  // +0xd548
    unsigned char m_padd550[0x90];
    MobBattleSubD5E0 m_subd5e0;  // +0xd5e0
    void Func153AC0(int index);  // sub_140153ac0
    int Func155F70();            // sub_140155f70
    int Func155E60();            // sub_140155e60
    int Func155E80();            // sub_140155e80
    int Func156190();            // sub_140156190
    int Func156590();            // sub_140156590
    int Func155D50();            // sub_140155d50
    void Func1535C0(XG::Game::Battle::Mob* mob);  // sub_1401535c0
    int Func155F80();            // sub_140155f80
    int Func156360();            // sub_140156360
    int Func156500();            // sub_140156500
    void Func157D70(int index);  // sub_140157d70
    void Func157D60(int index);  // sub_140157d60
    void Func157D40(int index);  // sub_140157d40
    void Func156FA0();           // sub_140156fa0
    MobStageGates* GetStageGates() { return reinterpret_cast<MobStageGates*>(reinterpret_cast<unsigned char*>(this) + 0x4dc8); }
    MobStageMarkers* GetStageMarkers() { return *reinterpret_cast<MobStageMarkers**>(m_pad0000 + 0x3970); }
    void Func158080(int player, int side, int index, int arg);  // sub_140158080
    int Func156210(int a, int b);  // sub_140156210
    int Func156200();            // sub_140156200
    int Func155E70();            // sub_140155e70
    int Func1564F0();            // sub_1401564f0
    int GetMode80() const { return *reinterpret_cast<const int*>(m_pad0000 + 0x80); }
    void Func158040(int player, int side, int index, int arg);  // sub_140158040
};
extern MobBattleSys* g_mob_battle_sys;  // dat_1415681c0
extern XG::Game::Battle::MobRelation g_mob_default_relation;  // dat_141487b38

// Object returned by sub_140064940 (battle system +0x4ab8, or null).
struct MobBattleObj4AB8 {
    int Func66A20(XG::Game::Battle::Mob* mob);   // sub_140066a20
    void Func66270(XG::Game::Battle::Mob* mob);  // sub_140066270
    void Func660C0(XG::Game::Battle::Mob* mob);  // sub_1400660c0
    void Func664C0(XG::Game::Battle::Mob* mob, float amount);  // sub_1400664c0
    int Func64CE0(XG::Game::Battle::Mob* mob);   // sub_140064ce0
    float Func64FE0(XG::Game::Battle::Mob* mob);  // sub_140064fe0
    int Func66860(XG::Game::Battle::Mob* mob, XG::Game::Battle::MobHitRecord* record, int kind);  // sub_140066860
    float Func646F0(XG::Game::Battle::Mob* mob, XG::Game::Battle::Mob* attacker);  // sub_1400646f0
    void Func65630(XG::Game::Battle::Mob* mob, XG::Game::Battle::Mob* attacker, float damage);  // sub_140065630
    void Func64AD0(XG::Game::Battle::Mob* mob, float* frames);  // sub_140064ad0
    void Func64B80(XG::Game::Battle::Mob* mob, float* rate);    // sub_140064b80
    void Func64E60(XG::Game::Battle::Mob* mob, float* scale);  // sub_140064e60
    void Func66AD0(int index);                   // sub_140066ad0
    void Func65E50(XG::Game::Battle::Mob* mob, XG::Game::Battle::MobHitRecord* record);  // sub_140065e50
    void Func65910(XG::Game::Battle::Mob* mob);  // sub_140065910
    void Func65F50(XG::Game::Battle::Mob* mob, XG::Game::Battle::Mob* other);  // sub_140065f50
    void Func64DB0(XG::Game::Battle::Mob* mob, float* scale);  // sub_140064db0
    void Func69B60(XG::Game::Battle::Mob* mob, int attacker);  // sub_140069b60
    void Func653C0(XG::Game::Battle::Mob* mob, int kind, int arg3, int arg4);  // sub_1400653c0
    void Func64C30(XG::Game::Battle::Mob* mob, float* seconds);  // sub_140064c30
    void Func68F70(int index);                                        // sub_140068f70
    void Func69560(int index, int voice, int arg3);                   // sub_140069560
    void Func69440(int index, XG::Game::Battle::Mob* mob, int arg3);  // sub_140069440
    void Func65C70(XG::Game::Battle::Mob* mob, XG::Game::Battle::MobHitRecord* record, int kind, int arg4, int arg5);  // sub_140065c70
};
MobBattleObj4AB8* MobGetBattleObj4AB8();  // sub_140064940

// Quest-side record of a mob (sub_1408147f0; GUESS: names).
struct MobQuestChara {
    int Func7DE420();  // sub_1407de420 (+0x2d4)
    unsigned char m_pad000[0x2dc];
    int m_state2dc;            // +0x2dc
    unsigned char m_pad2e0[0x24];
    unsigned int m_flags304;   // +0x304
    unsigned char m_pad308[0x50];
    int m_value358;  // +0x358
    unsigned char m_pad35c[0x84];
    unsigned int m_regain3e0;  // +0x3e0, 1 health, 2 ki, 4 stamina (GUESS: names)
    float m_health3e4;         // +0x3e4, per second
    float m_ki3e8;             // +0x3e8
    float m_stamina3ec;        // +0x3ec
    unsigned char m_pad3f0[0x04];
    int m_value3f4;  // +0x3f4
};
// Its virtual interface; only slots 40, 51, 52 and 85 are called here.
class MobQuestCastSlots {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf20();
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void vf26();
    virtual void vf27();
    virtual void vf28();
    virtual void vf29();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35();
    virtual void vf36();
    virtual void vf37();
    virtual void vf38();
    virtual void vf39();
    virtual void vf40(XG::Game::Battle::MobStatsB0* stats, int arg2, int arg3, int arg4, int arg5);
    virtual void vf41();
    virtual void vf42();
    virtual void vf43();
    virtual void vf44();
    virtual void vf45();
    virtual void vf46();
    virtual void vf47();
    virtual void vf48();
    virtual void vf49();
    virtual void vf50();
    virtual void vf51(int partSet, int arg2);
    virtual void vf52();
    virtual void vf53();
    virtual void vf54();
    virtual void vf55();
    virtual void vf56();
    virtual void vf57();
    virtual void vf58();
    virtual void vf59();
    virtual void vf60();
    virtual void vf61();
    virtual void vf62();
    virtual void vf63();
    virtual void vf64();
    virtual void vf65();
    virtual void vf66();
    virtual void vf67();
    virtual void vf68();
    virtual void vf69();
    virtual void vf70();
    virtual void vf71();
    virtual void vf72();
    virtual void vf73();
    virtual void vf74();
    virtual void vf75();
    virtual void vf76();
    virtual int vf77(int session);
    virtual void vf78();
    virtual void vf79();
    virtual void vf80();
    virtual void vf81();
    virtual void vf82();
    virtual void vf83();
    virtual void vf84();
    virtual int vf85();
};
MobQuestChara* MobFindQuestChara(XG::Game::Battle::Mob* mob);  // sub_1408147f0
int MobQuestFunc818A20(int id);  // sub_140818a20
int MobQuestFunc814DA0(int kind);  // sub_140814da0

// Quest battle system (GUESS: names).
struct MobQuestFlow {
    int Func771DD0();  // sub_140771dd0
};
struct MobQuestCasts {
    int GetCount();       // sub_1407e2eb0
    void* Get(int index);  // sub_1407e2e30
};
struct MobStyleShenron {
    void PlayEffect(int effect, int bone, XG::Eva::EmVector pos, void* dir, int arg5, int arg6);  // StyleShenronBattle, 0x140821380
};
struct MobQuestSys {
    int Func80F310(int mob_index);  // sub_14080f310
    int Func80DBA0(int cast);       // sub_14080dba0
    struct Rules {
        virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04(); virtual void vf05();
        virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
        virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15(); virtual void vf16(); virtual void vf17();
        virtual int vf18();
    };
    int IsRule3() {
        Rules* rules = GetRules();
        if (rules == nullptr) {
            return 0;
        }
        return rules->vf18() == 3 ? 1 : 0;
    }
    int IsRule6() {
        Rules* rules = GetRules();
        if (rules == nullptr) {
            return 0;
        }
        return rules->vf18() == 6 ? 1 : 0;
    }
    MobStyleShenron* GetStyleA18() {
        return *reinterpret_cast<MobStyleShenron**>(reinterpret_cast<unsigned char*>(this) + 0xa18);
    }
    Rules* GetRules() { return *reinterpret_cast<Rules**>(reinterpret_cast<unsigned char*>(this) + 0xa00); }
    MobQuestChara* FindChara(int id);  // sub_14006a7a0
    int Func0D03B0();               // folded with Mob::IsVfxState6 (0x1400d03b0)
    XG::Game::Vfx::IVfxOwner* GetOwner958() { return *reinterpret_cast<XG::Game::Vfx::IVfxOwner**>(m_pad938 + 0x20); }
    int Func80F3C0(int kind, XG::Game::Battle::Mob* mob, int arg3);  // sub_14080f3c0
    struct MobQuestTalk* GetTalk() { return *reinterpret_cast<struct MobQuestTalk**>(reinterpret_cast<unsigned char*>(this) + 0x918); }
    int Func0D0370();  // folded with Mob::IsVfxState4Or5 (0x1400d0370)
    unsigned char m_pad000[0x908];
    MobQuestFlow* m_flow908;   // +0x908
    unsigned char m_pad910[0x20];
    struct { int Func806460(int index); }* m_obj930;  // +0x930
    unsigned char m_pad938[0x28];
    MobQuestCasts* m_casts960;  // +0x960
};
extern MobQuestSys* g_mob_quest_sys;  // dat_1415681b8

extern const float g_mob_forward[4];   // dat_140f62cb0 (0, 0, -1)
extern const XG::Eva::EmVector g_mob_forwardv;  // the same vector
extern const XG::Eva::EmVector g_mob_upv;       // dat_140f62cd0 (0, 1, 0)
extern const float g_mob_round_down;  // dat_140f66f80 (0.99999988)
extern const float g_mob_low_height;  // dat_140f6e508 (1.0)
extern float g_mob_base_stamina;      // dat_1414878b0 (300.0)
extern float g_mob_pitch_max;         // dat_141487c80 (80 degrees)
extern float g_mob_pitch_min;         // dat_141487c84 (280 degrees)
float MobNearestAngle(float from, float to);  // sub_140278b90

struct MobUsedSkills {
    void Func1771B0(int kind, std::unordered_set<int>* out);  // sub_1401771b0 (GUESS: name)
};
struct MobBattleStats {
    void Report(int mob_index, int kind, int index);  // sub_140177fd0 (GUESS: name)
    void Func177A90(int mob_index, int combo);             // sub_140177a90
    void Func177C30(int mob_index, int kind, int skill);   // sub_140177c30
    void Func179560(int mob_index, float stamina);         // sub_140179560
    void Func177F10(int mob_index);                        // sub_140177f10
    void Func178940(int mob_index, float damage);          // sub_140178940
    void Func179B50(int mob_index, float seconds);         // sub_140179b50
    int Func1799D0(int mob_index, int stat, int slot);     // sub_1401799d0
    void Func177CB0(int mob_index, int type, int skill);   // sub_140177cb0
    void Func177D90(int mob_index, int slot);              // sub_140177d90
    void Func177B00(int mob_index, int stat);              // sub_140177b00
    int Func179E90(int mob_index);                         // sub_140179e90
    void Func178810(int mob_index);                        // sub_140178810
    int Func179DB0(int mob_index);                         // sub_140179db0
    void Func178BC0(int mob_index);                        // sub_140178bc0
    void Func177530(int mob_index);                        // sub_140177530
    int Func179810(int mob_index, int target, int stat, int slot, short id);  // sub_140179810
    void Func1773A0(int mob_index, int slot);              // sub_1401773a0
    void Func178DF0(int mob_index, float damage);          // sub_140178df0
    MobUsedSkills* Func177050(int mob_index);              // sub_140177050
};
extern MobBattleStats* g_mob_battle_stats;  // dat_14157f0b8

struct MobQuestDamage {
    void Func7F9670(int event1, int event2, float damage);  // sub_1407f9670
    void Func7FAC50(int event, float stamina);  // sub_1407fac50
};
extern MobQuestDamage* g_14157f958;
extern XG::Game::Battle::NeGbbCauseDamageStats* g_14157f950;
struct MobNetwork {
    int Func1FD910();  // sub_1401fd910
    void Send(XG::Game::Battle::NetPacketBase* packet, int arg2, int arg3);  // sub_1401fdee0 (GUESS: name)
    int Func1FDA40();  // sub_1401fda40
    int GetSession() const { return m_session50; }
    static unsigned int Func1FD890();  // sub_1401fd890, number of sessions
    static int Func1FDA90(int session);  // sub_1401fda90
    void SendTo(XG::Game::Battle::NetPacketBase* packet, int session, int arg3);  // sub_1401fdf00 (GUESS: name)
    int Func1FD9C0(int session);  // sub_1401fd9c0
    void Register(XG::Game::Battle::Mob* mob, int arg2);  // sub_1401fdc30 (GUESS: name)
    unsigned char m_pad00[0x18];
    int m_state18;
    unsigned char m_pad1c[0x34];
    int m_session50;  // +0x50, the own one
    int m_isHost54;   // +0x54 (GUESS: name)
};
extern MobNetwork* g_mob_network;  // dat_14157f0b0

struct MobTraining {
    int Func278550(int index);  // sub_140278550
};
extern MobTraining* g_mob_training;  // dat_141568188

// Effect request handed to the VFX system (0x80 bytes).
struct MobVfxParam {
    MobVfxParam() {
        m_effectId00 = 0;
        m_owner08 = nullptr;
        m_pos10 = XG::Eva::EmMathConst::vW;
        m_dir20 = XG::Eva::EmMathConst::vY;
        m_rot30 = XG::Eva::EmMathConst::vW;
        m_scale40 = XG::Eva::EmMathConst::vOne;
        m_value50 = 0;
        m_value54 = 0.0f;
        m_value58 = 0;
        m_value5c = 0;
        m_value60 = 0;
        m_value64 = -1;
        m_value68 = 0;
        XG::Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_value70 = zero;
    }
    int m_effectId00;
    int m_pad04;
    XG::Game::Vfx::IVfxOwner* m_owner08;
    XG::Eva::EmVector m_pos10;
    XG::Eva::EmVector m_dir20;
    XG::Eva::EmVector m_rot30;
    XG::Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    unsigned short m_value58;
    unsigned short m_pad5a;
    unsigned int m_value5c;
    unsigned int m_value60;
    int m_value64;
    int m_value68;
    int m_pad6c;
    XG::Eva::EmVector m_value70;
};

struct MobVfxSystem {
    void Play(const MobVfxParam* param, int arg3, int arg4, int arg5, int arg6, int arg7);  // nt_effects_and_vfx_140965080
    void Stop(const MobVfxParam* param, int arg3, int arg4);  // sub_140964230
    void Func963CF0(XG::Game::Vfx::IVfxOwner* owner);  // sub_140963cf0
    void Func964270(XG::Game::Vfx::IVfxOwner* owner);  // sub_140964270
    void Func963A60(XG::Game::Vfx::IVfxOwner* owner);  // sub_140963a60
    int Func963B70(XG::Game::Vfx::IVfxOwner* owner, int effect, int arg3, int arg4, int arg5);  // sub_140963b70
    int Func963B00(XG::Game::Vfx::IVfxOwner* owner, int arg2, int arg3, int arg4);  // sub_140963b00
    void Func963930(XG::Game::Vfx::IVfxOwner* owner, unsigned int mask, int arg3);  // sub_140963930 (mask is a bit set)
};
extern MobVfxSystem* g_mob_vfx_system;  // dat_141568368
// A camera effect of a fighter.
struct MobCameraEffectParam {
    int m_id00;
    XG::Game::Vfx::IVfxOwner* m_owner08;
    int m_value10;
    XG::Eva::EmVector m_pos20;
    unsigned __int64 m_value30;
    unsigned int m_screen38;  // of the split screen
    int m_value3c;
};
struct MobVfxSystem2 {
    void Play(const MobCameraEffectParam* param);      // sub_14079c570
    void Func79C2E0(XG::Game::Vfx::IVfxOwner* owner);  // sub_14079c2e0
};
extern MobVfxSystem2* g_mob_vfx_system2;  // dat_14157f980 (Lobby::VfxSystem2)
void MobSetValueInRange(int first, int last, int value);  // sub_1403641e0 (GUESS: name)
void MobFunc364130(int arg1, int arg2);  // sub_140364130

struct MobLinkSystem {
    // Forwards to sub_140260060 on the record found for (id1, id2).
    void Release(int id1, int id2, XG::Game::Battle::Mob* mob, float value, float arg5);  // sub_14025d760 (GUESS: name)
};
extern MobLinkSystem* g_mob_link_system;  // dat_14157f960
extern XG::Game::Battle::Shot::Manager* g_shotManager14157f960;  // the same object

// State predicates shared with other battle code (GUESS: names).
int MobIsAwokenState(const XG::Game::Battle::Mob* mob);  // sub_140121020 (+0x15c0 is 0x12/0x33)
int MobStateFunc120B90(int state);                       // sub_140120b90
int MobStateFunc120BB0(int state);                       // sub_140120bb0
int MobStateFunc120040(int bacId);                       // sub_140120040, bacId + 2
int MobStateFunc120050(int bacId);                       // sub_140120050, bacId + 3
int MobStateFunc120650(int state);                       // sub_140120650
int MobFunc120BD0(XG::Game::Battle::Mob* mob);           // sub_140120bd0
int MobStateFunc1208D0(int state);                       // sub_1401208d0, states 0x13 to 0x15
int MobStateFunc121000(int state);                       // sub_140121000, states 0x12 and 0x33
int MobCharCodeToId(const char* code);                   // sub_140290000
void MobFunc105290(XG::Game::Battle::Mob* mob);          // sub_140105290
void MobBodyAnimSetFrame(XG::Game::Battle::MobBodyAnim* anim, float frame);  // sub_14028b8f0
int MobCheckAltCancel(XG::Game::Battle::Mob* mob);       // sub_1402793e0
int MobFunc120520(XG::Game::Battle::Mob* mob);           // sub_140120520
int MobFunc1205B0(XG::Game::Battle::Mob* mob);           // sub_1401205b0
XG::Eva::EmQuat* MobQuatMultiply(XG::Eva::EmQuat* value, const XG::Eva::EmQuat* rhs);  // sub_140098350
void MobRotateY(XG::Eva::EmMatrix* out, const XG::Eva::EmMatrix* in, float sine, float cosine);  // sub_140077b90 (GUESS: name)
void MobQuatToAngles(const XG::Eva::EmVector* rotate, float* pitch, float* yaw);  // sub_140279130 (GUESS: name)
void MobQuatToMatrix(XG::Eva::EmMatrix* out, const XG::Eva::EmVector* rotation);  // sub_140096e50 (GUESS: name)
void MobQuatBetween(XG::Eva::EmVector* out, const XG::Eva::EmVector* from, const XG::Eva::EmVector* to);  // sub_140096fa0 (GUESS: name)
XG::Eva::EmVector* MobGetJumpDir(XG::Eva::EmVector* out, XG::Game::Battle::Mob* mob, float maxTurn);  // sub_14011f410 (GUESS: name)
int MobIsZero(const XG::Eva::EmVector* v);  // sub_1400d0e90 (GUESS: name)
int MobQuestFunc8176F0();  // sub_1408176f0
int MobQuestFunc817830();  // sub_140817830
int MobQuestFunc818900(XG::Game::Battle::Mob* mob, int arg);  // sub_140818900
extern const float g_mob_same_dir;  // dat_1414877e4 (GUESS: name)
extern const float g_mob_move_turn;  // dat_141487ccc (GUESS: name)
extern const float g_mob_turn_min;  // dat_141487c7c
extern int g_mob_form_color_frames;  // dat_1414877ec (GUESS: name)
int MobQuestFlagTest(int flag);
int MobSameSkill(int id1, int id2);                      // sub_140263080 (GUESS: name)
const int* MobSkillHasFile(int id, unsigned int mask);   // sub_140263180 (GUESS: name)
int MobFunc13ABD0(XG::Game::Battle::Mob* mob, XG::Game::Battle::MobHitRecord* record, XG::Game::Battle::MobGrabResult* result);  // sub_14013abd0
int MobMotionIsOver(void* motion);                       // sub_140290230 (GUESS: name)
void MobHalvesToFloats(float* out, const unsigned short* in, int count);  // sub_1400e1130 (GUESS: name)
void MobFloatsToHalves(unsigned short* out, const float* in, int count);  // sub_1400bb620 (GUESS: name)
const int* MobFindBacEntry(const XG::Game::Battle::MobSub11D0* action, int bacId, void* file, int arg4, int* index);  // sub_1400f4940 (GUESS: name)
int MobFormStep(int kind);                               // sub_1401201a0, 1 to 3 (GUESS: name)
extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime();
extern const char* const g_mob_stamina_skills[1];         // dat_141487b40, "GKS"
extern float g_mob_support_time;                          // dat_141487b30, 0.2 seconds
int MobFunc120630(XG::Game::Battle::Mob* mob);           // sub_140120630
int MobStateFunc120830(int state);                       // sub_140120830
int MobFunc279B00(XG::Game::Battle::Mob* mob);           // sub_140279b00
float MobFunc279940(int kind);                           // sub_140279940
float MobFunc0C90D0(const XG::Game::Battle::MobStatsB0* stats);            // sub_1400c90d0
extern XG::Game::Battle::MobCharacterFiles* g_mob_files;  // dat_141568238
// Tells the other machines about an owner that is gone (GUESS: names).
struct MobOwnerNews {
    void Send(unsigned short to, unsigned short cast, unsigned short from, unsigned short count, unsigned char elsewhere);  // sub_140201e40
};
extern MobOwnerNews* g_mob_owner_news;                   // dat_14157f968
// Object a fighter hit or threw, in the lists at Mob +0x18a0 (GUESS: names).
class MobHitObject {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual const XG::Eva::EmVector* vf11(); virtual void vf12(); virtual void vf13(); virtual int vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28(); virtual void vf29();
    virtual int vf30(); virtual int vf31();
};
// Action that follows once such an object is near, in the list at Mob +0x1a58 (GUESS: names).
struct MobFollowUpData {
    unsigned char m_pad00[0x08];
    unsigned char m_kind08;  // 0 any object, 1 the one named below
    unsigned char m_pad09[0x03];
    int m_bacId0c;
    unsigned short m_bone10;
    unsigned char m_pad12;
    signed char m_group13;
    int m_id14;
    float m_distance18;
    float m_angle1c;  // degrees, negative for behind the bone
};
struct MobFollowUp {
    int m_once00;
    const MobFollowUpData* m_data08;
};
// What a ray hit (CameraRayHit of the cameras).
struct MobRayBody {
    MobRayBody() : m_body00(0xffffff), m_key04(0xffff), m_unk08(-1), m_surface0c(0), m_unk10(-1), m_unk18(nullptr) {}
    unsigned int m_body00;
    unsigned short m_key04;
    int m_unk08;
    int m_surface0c;  // kind of ground, 3 for water (GUESS)
    int m_unk10;
    void* m_unk18;
};
struct MobRayHit {
    MobRayHit() : m_unk68(nullptr) {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
    }
    int GetSurface();  // folded, 0x1402df4a0
    XG::Eva::EmVector m_pos00;
    XG::Eva::EmVector m_normal10;
    float m_fraction20;
    MobRayBody m_bodies28[2];
    void* m_unk68;
};
int MobCastRay(const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, XG::Eva::EmVector* pos,
               XG::Eva::EmVector* normal, MobRayHit* hit);  // sub_1401441f0
struct MobStageEffect {
    unsigned char m_pad00[0x70];
    void* m_work70;
};
extern std::vector<MobStageEffect*> g_mob_stage_effects;  // dat_141587a58
void MobFunc1051B0(XG::Game::Battle::Mob* mob);          // sub_1401051b0
int MobFunc1206F0(XG::Game::Battle::Mob* mob);           // sub_1401206f0
float MobFunc1203A0(XG::Game::Battle::Mob* mob);         // sub_1401203a0, health per frame
int MobStateFunc1206D0(int state);                       // sub_1401206d0
float MobFunc1202C0(XG::Game::Battle::Mob* mob);         // sub_1401202c0, ki per frame
float MobFunc120330(XG::Game::Battle::Mob* mob);         // sub_140120330, stamina per frame
int MobGetGoalStage(int goal, int stage);                // sub_1408199b0 (GUESS: name)
extern float g_mob_near_distance;                        // dat_141487b48, squared
extern float g_mob_far_distance;                         // dat_141487b4c, squared
int MobBodyAnimLoops(XG::Game::Battle::MobBodyAnim* anim);  // sub_14028b6c0 (GUESS: name)
void MobBodyAnimSetLoop(XG::Game::Battle::MobBodyAnim* anim, int on, float start, float end);  // sub_14028b9c0 (GUESS: name)
void MobActionFunc0EEEE0(XG::Game::Battle::MobAction* action);  // sub_1400eeee0
void MobActionFunc0EF940(XG::Game::Battle::MobAction* action);  // sub_1400ef940
void MobActionFunc0EEDB0(XG::Game::Battle::MobAction* action);  // sub_1400eedb0
void MobActionFunc0F41D0(XG::Game::Battle::MobAction* action);  // sub_1400f41d0
int MobFunc06D1B0(int id);                               // sub_14006d1b0, returns its argument
int MobFunc279600(XG::Game::Battle::Mob* mob);           // sub_140279600
extern const int g_mob_no_skill;                         // dat_140f6dcf8, -1
int MobFunc120D30(XG::Game::Battle::Mob* mob, int action);  // sub_140120d30
void MobGetVelocity(XG::Game::Battle::Mob* mob, XG::Eva::EmVector* velocity, XG::Eva::EmVector* accel);  // sub_14011e370 (GUESS: name)
void MobAimHistoryInit(void* history);  // sub_140112fc0 (GUESS: name)
void MobAimSlotsInit(void* slots, int count);  // sub_140112f80 (GUESS: name)
int MobSweepPoint(const XG::Eva::EmVector* from, XG::Eva::EmVector* to, int layers);  // sub_1401441a0 (GUESS: name)
int MobSkillFunc262CA0(int slot, int id, int chara);     // sub_140262ca0
int MobSkillFunc262930(int slot, int id, int chara);     // sub_140262930
short MobAngleToShort(float angle);                      // sub_1400e1310 (GUESS: name)
short MobCommandIndex(const void* table, const void* entry);  // sub_140195e60 (GUESS: name)
unsigned char MobHookGetKind(XG::Game::Battle::MobStatusHook* hook);  // folded, 0x14006f890 (GUESS: name)
extern unsigned int g_mob_send_interval;                 // dat_141487bc0
struct MobOnlineSession {
    bool IsOnline();  // sub_140850b50
};
struct MobOnline {
    MobOnlineSession* GetSession();  // sub_140828ce0
};
extern MobOnline* g_mob_online;                          // dat_141568310
struct MobSetupResources {
    void Func295890(XG::Game::Battle::MobStatsB0* stats, const XG::Game::Battle::MobPlayerSetup* setup, MobLocalPlayers* players,
                    int flag, bool online, int bonus, int index);  // sub_140295890
};
extern void* g_mob_resources;                            // dat_141568318
// Talks and choices near a fighter, quest system +0x918 (GUESS: names).
struct MobQuestTalk {
    int Func801100(XG::Game::Battle::Mob* mob, int index);  // sub_140801100
    void Func8009E0(int index);                             // sub_1408009e0
    unsigned char m_pad00[0x50];
    int m_choice50;  // -1 for none
};
const void* MobGetPacketData(XG::Game::Battle::NetPacketBase* packet);  // sub_14020ef00 (GUESS: name)
int MobQuestPermits(int feature);                        // sub_140818df0 (GUESS: name)
void MobDrawAura(XG::Game::Battle::MobBody* body, XG::Game::Battle::MobSub63F0* fade);  // sub_1402a1fe0 (GUESS: name)

// Effect that runs with a skill set (GUESS: names).
class MobSetEffect {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13();
    virtual int IsAlive();  // slot 14
};

__forceinline bool MobHasEffect(const std::vector<MobSetEffect*>& effects, MobSetEffect* effect) {
    for (std::vector<MobSetEffect*>::const_iterator it = effects.begin(); it != effects.end(); ++it) {
        if (*it == effect) {
            return true;
        }
    }
    return false;
}

// Payloads of the network events a fighter takes (GUESS: names). The head has
// the sender in byte 2 and a small index in byte 3.
using XG::Game::Battle::MobNetHead;
using XG::Game::Battle::MobNetHit;
using XG::Game::Battle::MobNetState;
struct MobNetNumber {
    MobNetHead m_head;
    int m_value08;
};
struct MobNetKi {
    MobNetHead m_head;
    float m_ki08;
    int m_awoken0c;
    int m_awoken10;
    float m_stamina14;
};
struct MobNetPair {
    MobNetHead m_head;
    short m_fighter08;
    unsigned short m_value0a;
};
struct MobNetScores {
    MobNetHead m_head;
    unsigned char m_mask08;
    unsigned char m_pad09[0x03];
    int m_values0c[3];
    int m_total18;
};
typedef std::list<std::unique_ptr<MobNetHit>> MobStateList;
// A state as the difference to the one with number m_base08 (0x44 bytes).
struct MobNetStateDelta {
    MobNetStateDelta() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x22;
        m_head.m_subType01 = 0x24;
        m_head.m_session02 = -1;
    }
    MobNetHead m_head;
    int m_base08;
    unsigned char m_data0c[0x38];
    void Make(const MobNetHit* state, const MobNetHit* base);  // sub_14021db50 (GUESS: name)
    int GetSize() const;  // sub_14021d430 (GUESS: name)
};
// The few values that machines far from the fighter get.
struct MobNetStateBrief {
    MobNetStateBrief() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x22;
        m_head.m_subType01 = 0x25;
        m_head.m_session02 = -1;
    }
    void Fill(const MobNetHit* state);  // sub_14021dfd0 (GUESS: name)
    MobNetHead m_head;
    unsigned char m_data08[0x0c];
};
// Health that comes back, Mob +0x66e0 (GUESS: names).
struct MobRegain {
    float m_most00;
    float m_value04;
    unsigned char m_pad08[0x30];
    int m_active38;
    float m_left3c;  // frames
    float m_total40;
};
int MobIsAvatar(int chara);                              // sub_1402900c0 (GUESS: name)
extern XG::Game::Battle::MobStatsB0 g_mob_default_stats;  // dat_1414877f0

// Views of what vf16 reads (GUESS: names).
struct MobBodySize {
    unsigned char m_pad00[0x38];
    float m_centerHeight38;
    float m_radius3c;
    float m_height40;
};
struct MobCharaFile {
    int GetSoundBank(int fallback);  // sub_140298240
    int GetVoiceBank(int fallback);  // sub_1402982a0
    void* Func2980B0();              // sub_1402980b0
    void* m_unk00;
    const MobBodySize* m_size08;
    unsigned char m_pad10[0xc0];
    int m_charad0;
    int m_costumed4;
    unsigned char m_padd8[0x30];
    int m_hasFallback108;
    unsigned char m_pad10c[0x54];
    int m_bodyPartSet160;
};
struct MobBodyScale {
    unsigned char m_pad00[0x10];
    float m_sphere10;  // for the spheres on bone 2
    float m_sphere14;  // for the spheres on bone 4
    float m_radius18;
    float m_height1c;
};
struct MobBodyScales {
    const MobBodyScale* Find(int chara, int costume);  // sub_14085c850
};
struct MobBodyActions {
    int Find(int height, float size);  // sub_140862670 (GUESS: names)
};
struct MobCharaDb {
    MobBodyScales* GetBodyScales();  // sub_14086a7d0
    struct MobBodyActions* GetBodyActions();  // sub_14086ad20
};
extern MobCharaDb* g_mob_chara_db;  // dat_141568308
struct MobSoundBanks {
    int IsBankLoaded(int bank) const;  // Sound::System, 0x140363140
};
extern const MobSoundBanks* g_mob_sound;  // dat_1415681f0
// What the fighter sees, stats +0x180.
struct MobSight {
    float m_fovX00;
    float m_fovY04;
    float m_far08;
    XG::Eva::EmFrustum m_frustum0c;
};
int MobFunc1205D0(XG::Game::Battle::Mob* mob);           // sub_1401205d0
XG::Game::Battle::Mob* MobGetByIndex(int index);         // sub_1402799e0
int MobIsInBattle(XG::Game::Battle::Mob* mob);           // sub_1402798f0 (GUESS: name)
void MobAimAt(XG::Game::Battle::Mob* mob, XG::Game::Battle::Mob* target, int arg);  // sub_140078380 (GUESS: name)

struct MobPortraitCameras {
    XG::Eva::EmCamera* GetMainCamera();  // sub_1400b9180
};

extern void* g_mob_physics;  // dat_1415827e8 (GUESS: name)
// What a cast through the whole world hits (GUESS: names).
struct MobWorldHit {
    unsigned char m_pad00[0x54];
    int m_layer54;  // 3 is the edge of the stage
    unsigned char m_pad58[0x18];
};
void MobWorldCastAll(void* world, const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, std::vector<MobWorldHit>* hits);  // sub_140144560
XG::Game::Battle::Mob* MobFindTarget(XG::Game::Battle::Mob* mob);  // sub_14011ff30 (GUESS: name)
void MobFuncBDC80(float* from, float* seconds);  // sub_1400bdc80
int MobGetSkillLevel(XG::Game::Battle::Mob* mob, int id, int kind);  // sub_1400c97e0 (GUESS: name)
int MobActionGetFrame(XG::Game::Battle::MobAction* action);          // 0x1400f4b80, 16.16
void MobGetTargetPos(XG::Game::Battle::MobSub1FD0* aim, XG::Eva::EmVector* out);  // sub_14010eef0 (GUESS: name)
int MobFunc818520(int index);  // sub_140818520
float MobFunc13A960(XG::Game::Battle::Mob* mob, int part);         // sub_14013a960
float MobCalcDamage(float attack, float amount, float factor);     // sub_14011f1f0 (GUESS: name)
const XG::Game::Battle::MobHitTable* MobFindHitTable(const void* file, int id);  // sub_1400c82a0 (GUESS: name)
const char* MobGetSkillCode(const void* file, int id);             // sub_1402c5930 (GUESS: name)
extern const char* g_mob_finish_skills[4];                         // dat_141487ba0
int MobIsExcluded(void* exclusions, int kind, int session);  // sub_140212a10 (GUESS: name)
extern void* g_mob_exclusions;  // dat_14157f970
struct MobUltBlocker {
    int IsBlocked();  // folded, 0x140043140
};
extern MobUltBlocker* g_mob_ult_blocker;  // dat_1415681e0
extern float g_mob_command_time;  // dat_141487b30, 0.2

// A sphere of the fighter's body (Mob +0x310).
struct MobBodySphere {
    int m_bone00;  // -1 for none
    unsigned char m_pad04[0x0c];
    XG::Eva::EmVector m_pos10;
    float m_radius20;
    int m_priority24;
    unsigned char m_pad28[0x08];
};

// Numbers the volumes that a fighter gives to the hit system.
struct MobVolumeIds {
    // The number of a volume stays the same while the layer does.
    __forceinline void Fill(XG::Game::Battle::HitAttackVolume* volume) {
        std::vector<int>& ids = m_mob->GetVolumeIds();
        int id;
        if (ids.size() > static_cast<unsigned __int64>(*m_count)) {
            id = ids[*m_count];
        } else {
            reinterpret_cast<unsigned int&>(volume->m_padD4) |= 6;
            id = (m_mob->GetIndex() << 7) + *m_count;
            ids.push_back(id);
        }
        volume->m_hitId74 = id;
        volume->m_layer78 = *m_layer;
        volume->m_ownerMobSlot7c = m_mob->GetIndex();
        ++*m_count;
    }
    void FillVolume(XG::Game::Battle::HitAttackVolume* volume);  // sub_1400c0720, the same out of line
    XG::Game::Battle::Mob* m_mob;
    int* m_count;
    int* m_layer;
};
// Gives the shape of a physics body to the hit system.
struct MobBodyVolumes {
    void Add(void* world, const unsigned int* id, int priority);  // sub_1400c0250 (GUESS: name)
    MobVolumeIds* m_ids;
    XG::Game::Battle::Hit** m_hit;
};

inline XG::Eva::EmVector MobTransform(const XG::Eva::EmVector& pos, const XG::Eva::EmMatrix& matrix) {
    const __m128* rows = matrix.r;
    XG::Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(pos.x), rows[0]), _mm_mul_ps(_mm_set1_ps(pos.y), rows[1])),
                                  _mm_mul_ps(_mm_set1_ps(pos.z), rows[2])), rows[3]);
    return out;
}

// Callbacks of the portrait drawing, the first argument is the fighter.
void MobPortraitPrepare(void* mob, XG::Game::Common::PortraitRenderingSetupParam& param);  // nt_boot_and_camera_1400E4140
void MobPortraitFinish(void* mob, XG::Game::Common::PortraitRenderingSetupParam& param);   // sub_1400e40f0
void MobPortraitDrawColor(void* mob, XG::Eva::EmDrawContext* context);                     // 0x1400e4010
void MobPortraitDrawNormal(void* mob, XG::Eva::EmDrawContext* context);                    // 0x1400e4030
void MobPortraitSetLight(void* mob, const XG::Eva::EmVector& a, const XG::Eva::EmVector& b, XG::Eva::EmVector& c);  // sub_1400e4a50
void MobPortraitGetLight(void* mob, XG::Eva::EmVector& a, XG::Eva::EmVector& b, XG::Eva::EmVector& c);              // sub_1400e4050

// Finds the nearest fighter that aims at m_self and notes all of them in its slots.
struct MobLockerSearch {
    XG::Game::Battle::Mob* Find();  // sub_1400c0510 (GUESS: name)
    // 1 when the fighter is an opponent that aims at the one searched for, or the other way round.
    __forceinline int Aims(XG::Game::Battle::Mob* mob);
    XG::Game::Battle::Mob* m_self;
    XG::Game::Battle::Mob** m_self08;
};

extern const int g_mob_support_effects[6];         // dat_140f6b3a8
extern const int g_mob_support_target_effects[6];  // dat_140f6b3c0
int MobQuestFunc816B70();                                // sub_140816b70, stage of the quest
int MobBodyCastRay(void* body, const XG::Eva::EmVector* from, const XG::Eva::EmVector* to, int layers, void* arg5, void* arg6, void* arg7);  // 0x140143d10
void* MobGetStagePoint(const char* name, void* markers, XG::Eva::EmVector* pos, XG::Eva::EmVector* dir);  // sub_140279a10
int MobIsWayFree(XG::Game::Battle::Mob* mob, const XG::Eva::EmVector* way, int arg);  // 0x14011f210 (GUESS: name)
const XG::Game::Battle::MobHitEntry* MobGetGuardedHit();  // sub_140120070 (GUESS: name)

inline XG::Eva::EmVector operator*(const XG::Eva::EmVector& a, float scale) {
    XG::Eva::EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(scale), a.v);
    return r;
}
inline XG::Eva::EmVector operator/(const XG::Eva::EmVector& a, float scale) {
    XG::Eva::EmVector r;
    r.v = _mm_div_ps(a.v, _mm_set1_ps(scale));
    return r;
}
inline float MobMin(float a, float b) { return a < b ? a : b; }
inline float MobMax(float a, float b) { return a > b ? a : b; }
inline float MobAbs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

union MobHalf {
    unsigned int m_bits;
    float m_value;
    struct {
        unsigned int m_mantissa : 23;
        unsigned int m_exponent : 8;
        unsigned int m_sign : 1;
    } m_parts;
};

__forceinline float HalfToFloat(unsigned int half) {
    MobHalf result;
    if ((half & 0x7fff) == 0) {
        result.m_bits = half << 16;
    } else {
        unsigned int rest = ((half & 0xffff8000) << 3) | (half & 0x3ff);
        int exponent = static_cast<int>((half >> 10) & 0x1f) - 15 + 127;
        result.m_bits = rest << 13;
        result.m_parts.m_exponent = exponent;
    }
    return result.m_value;
}

__forceinline int FloatToHalf(float value) {
    int bits = *reinterpret_cast<int*>(&value);
    int sign = bits >> 31;
    int exponent = ((bits >> 23) & 0xff) - 127;
    int mantissa = bits & 0x7fffff;
    if (exponent < -14) {
        exponent = -15;
        mantissa = 0;
    } else if (exponent >= 16) {
        if (exponent == 128) {
            if (mantissa != 0) {
                int quiet = (mantissa >> 18) & 1;
                mantissa &= 0x3ff;
                if (quiet) {
                    mantissa |= 0x400;
                }
            }
        } else {
            mantissa = 0;
        }
        exponent = 16;
    } else {
        mantissa >>= 13;
    }
    return (((exponent + 15) << 10) & 0x7c00) | (sign << 15) | mantissa;
}

__forceinline void SetFloat(void* out, float value) { *static_cast<float*>(out) = value; }

__forceinline void HalfToVector(XG::Eva::EmVector* out, const unsigned short* half) {
    out->x = HalfToFloat(half[0]);
    out->y = HalfToFloat(half[1]);
    out->z = HalfToFloat(half[2]);
}
int MobQuestFunc816010();                                // sub_140816010, players that take part
void MobDirToAngles(const XG::Eva::EmVector* dir, float* yaw, float* pitch, float* roll);  // sub_1402792a0
int MobBcmEntryIndex(const void* file, const void* entry);  // sub_140195e60
int MobBcmEntryStat(const void* entry);                  // sub_1401771d0
XG::Game::Battle::MobStatsB0::SkillData* MobFindSkillData(int slot, int id);  // sub_140262880
int MobSkillFunc2C5B70(int kind);                        // sub_1402c5b70, first id of a kind of skill
int MobFunc10BB20(XG::Game::Battle::Mob* mob, XG::Game::Battle::MobHitRecord* record);  // sub_14010bb20
int MobFunc120880(int model);                            // sub_140120880, "BRL", "BUL" or "ZMD"
void MobTranslate(XG::Eva::EmMatrix* m, const XG::Eva::EmVector* offset);  // sub_140079ff0
int MobIsKind1(int kind);                                // sub_140279ac0

// States 0x27..0x2d other than 0x29 (GUESS). The separate early returns keep
// the two bounds unfused (a single && chain becomes one range check).
inline int MobIsState27To2D(int state) {
    if (state == 0x29 || state <= 0x26) {
        return 0;
    }
    return state < 0x2e;
}

// Stack object built by vf74 with 0x80 before each query (GUESS: name).
struct MobRangeQuery {
    int Check(XG::Game::Battle::Mob* mob, const void* pos);  // sub_14011fb50; null pos uses mob +0x1d70
    int m_mask;
};

class MobEventCast {
public:
    virtual void vf00();
#define XG_MOB_EVENT_SLOT(n) virtual void vf##n();
    XG_MOB_EVENT_SLOT(01) XG_MOB_EVENT_SLOT(02) XG_MOB_EVENT_SLOT(03) XG_MOB_EVENT_SLOT(04)
    XG_MOB_EVENT_SLOT(05) XG_MOB_EVENT_SLOT(06) XG_MOB_EVENT_SLOT(07) virtual void vf08(int arg1, int arg2);
    XG_MOB_EVENT_SLOT(09) XG_MOB_EVENT_SLOT(10) XG_MOB_EVENT_SLOT(11) XG_MOB_EVENT_SLOT(12)
    XG_MOB_EVENT_SLOT(13) XG_MOB_EVENT_SLOT(14) XG_MOB_EVENT_SLOT(15) XG_MOB_EVENT_SLOT(16)
    XG_MOB_EVENT_SLOT(17) XG_MOB_EVENT_SLOT(18) XG_MOB_EVENT_SLOT(19) XG_MOB_EVENT_SLOT(20)
    XG_MOB_EVENT_SLOT(21) XG_MOB_EVENT_SLOT(22) XG_MOB_EVENT_SLOT(23) XG_MOB_EVENT_SLOT(24)
    XG_MOB_EVENT_SLOT(25) XG_MOB_EVENT_SLOT(26) XG_MOB_EVENT_SLOT(27) XG_MOB_EVENT_SLOT(28)
    XG_MOB_EVENT_SLOT(29) XG_MOB_EVENT_SLOT(30) XG_MOB_EVENT_SLOT(31) XG_MOB_EVENT_SLOT(32)
    XG_MOB_EVENT_SLOT(33) XG_MOB_EVENT_SLOT(34) virtual void vf35(int arg); XG_MOB_EVENT_SLOT(36)
    XG_MOB_EVENT_SLOT(37) XG_MOB_EVENT_SLOT(38) XG_MOB_EVENT_SLOT(39) XG_MOB_EVENT_SLOT(40)
    XG_MOB_EVENT_SLOT(41) XG_MOB_EVENT_SLOT(42) XG_MOB_EVENT_SLOT(43) virtual void vf44(int player, float damage, int keepAlive);
    XG_MOB_EVENT_SLOT(45) XG_MOB_EVENT_SLOT(46) XG_MOB_EVENT_SLOT(47)
#undef XG_MOB_EVENT_SLOT
    virtual void OnMobDefeated();  // slot 48 (GUESS: name)
    virtual void vf49();
    virtual void OnKnockedOut(int attacker);  // slot 50 (GUESS: name)
    unsigned char m_pad008[0x2f4];
    unsigned int m_flags2fc;  // +0x2fc
    unsigned char m_pad300[0x04];
    unsigned int m_flags304;  // +0x304
    unsigned char m_pad308[0x50];
    int m_value358;  // +0x358
    unsigned char m_pad35c[0xc0];
    int m_value41c;  // +0x41c
    int m_value420;  // +0x420
    void Set414(int a, int b);  // 0x1407e0bd0
};

int xv2p_ProtectIsGbbMode();
MobEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Battle {

Mob::~Mob() {
    vf15();
}

void Mob::vf35() {
    if (m_owned4e0 != nullptr) {
        delete m_owned4e0;
        m_owned4e0 = nullptr;
    }
}

void Mob::vf45(void* arg) {
    MobBody* body = m_body4d8;
    if (body != nullptr && vf43(1)) {
        unsigned int flags = m_flags74;
        if ((flags & 0x100) == 0) {
            unsigned int mask = 0;
            if ((flags & 0x200) != 0) {
                mask |= 1;
            }
            if ((flags & 0x400) != 0) {
                mask |= 2;
            }
            if (m_sub6430.m_layer_mask != mask) {
                for (unsigned int i = 0; i < 10; ++i) {
                    body->SetLayerWeight(i, 0.0f, ~mask);
                    body->SetLayerWeight(i, 1.0f, mask);
                }
                m_sub6430.m_layer_mask = mask;
            }
        }
        body->vf09(arg);
    }
}

#define XG_MOB_FORWARD(method, target)              \
    void Mob::method(void* arg) {                   \
        MobBody* body = m_body4d8;                  \
        if (body != nullptr && vf43(1)) {           \
            body->target(arg);                      \
        }                                           \
    }

XG_MOB_FORWARD(vf47, vf13)
XG_MOB_FORWARD(vf48, vf14)
XG_MOB_FORWARD(vf49, vf15)
XG_MOB_FORWARD(vf51, vf16)
XG_MOB_FORWARD(vf52, vf17)
XG_MOB_FORWARD(vf53, vf18)

#undef XG_MOB_FORWARD

void Mob::vf46(void* arg) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        MobBody* body = m_body4d8;
        if (body != nullptr && vf43(0)) {
            body->vf11(arg);
        }
    }
}

int Mob::vf54() {
    int value = m_state4e8->m_value18;
    switch (GetControlKind()) {
    case 1:
    case 3:
        if (value == 0) {
            return 0;
        }
        break;
    }
    return g_mob_mode_gate->IsBlocked();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Battle {

int Mob::vf11(MobMessage* message) {
    if (message->m_head08->m_target02 == m_index44) {
        if (static_cast<unsigned int>(GetControlKind()) > 1 || message->GetType() == 0x26) {
            return 0;
        }
    }
    return 1;
}

void Mob::vf25() {
    switch (GetControlKind()) {
    case 2:
    case 3:
        m_unk2730 = 0;
        break;
    }
    m_list2840.Clear();
    m_unk2850 = nullptr;
    m_unk2858 = nullptr;
    m_unk2860 = nullptr;
}

void Mob::vf27() {
    Func121040();
    vf22();
    if (m_bad_status.m_hook1f0 != nullptr) {
        m_bad_status.m_hook1f0->vf01();
    }
    Func0D9E10();
}

// First physics world, or null when none is registered.
inline void* GetMobPhysWorld() {
    if (static_cast<int>(g_phys_worlds.size()) > 0 && g_phys_worlds[0] != nullptr) {
        return g_phys_worlds[0]->m_world70;
    }
    return nullptr;
}

void Mob::vf34() {
    vf35();
    m_owned4e0 = new (nullptr, -1, nullptr) PhysVarChar(GetMobPhysWorld(), this);
    if (m_owned4e0 != nullptr) {
        m_owned4e0->Activate();
        m_phys_value641c = m_owned4e0->m_value88;
    }
}

void Mob::vf36(float seconds) {
    unsigned int time = static_cast<unsigned int>(seconds * 3932160.0f);
    m_bad_status.AddTime(&time);
}

void Mob::vf63() {
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    m_flags78 |= 0x300;
    if (m_owned4e0 != nullptr) {
        m_flags78 |= 1;
    }
    m_flags54 |= 0x8000000;
    m_flags78 |= 0x20000;
    m_flags74 |= 0x800;
    if (xv2p_ProtectIsGbbMode()) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->OnMobDefeated();
        }
    }
}

int Mob::vf81() {
    if (vf77(-1) == 11) {
        return 0;
    }
    if (vf62() == 0 && vf77(-1) == 12) {
        return 0;
    }
    return 1;
}

void Mob::vf83(int blocked, int, int, int, unsigned char* out5, short* out6, short* out7) {
    if (blocked) {
        *out5 = 0;
        *out6 = 0;
        *out7 = 0x21;
    }
}

void Mob::vf84(int blocked, int, int, unsigned __int64, const MobHitEntry*, int, int, int* out8, int* out9) {
    if (blocked) {
        *out8 = 0;
        *out9 = 0x3a;
    }
}

// Kind of skill in each equipped slot (dat_140f6c340): 0 super, 1 ultimate,
// 2 awoken, 4 blast, 5 evasive. vf29 skips the blast.
// Payloads of the two packets about defeats and damage (GUESS: names).
struct MobStateDamageStatsData {
    unsigned char m_type00;
    unsigned char m_subType01;
    signed char m_index02;
    unsigned char m_pad03;
    int m_value04;
    signed char m_mask08;  // the slots that follow, bit 6: the total is there
    unsigned char m_pad09[0x03];
    int m_damage0c[3];
    float m_total18;
};
// The start of the packets below.
struct MobPacketHead {
    unsigned char m_type00;
    unsigned char m_subType01;
    signed char m_index02;
    unsigned char m_pad03;
    int m_sequence04;
};
struct MobStateResponceData {
    unsigned char m_type00;
    unsigned char m_subType01;
    signed char m_index02;
    signed char m_session03;
    int m_sequence04;
};
struct MobStatusUpData : MobPacketHead {
    float m_ki08;
    int m_value0c;
    int m_value10;
    float m_stamina14;
};
struct MobStateJustGuardData : MobPacketHead {
    short m_by08;
    unsigned short m_flags0a;
};
struct MobStateDokabakiData : MobPacketHead {
    short m_value08;
    short m_session0a;
};
struct MobStatePlayerRaidHypnoDamageBreakData : MobPacketHead {
    short m_mob08;
    short m_pad0a;
};
struct MobStateTimeStopDamageData : MobPacketHead {
    short m_mob08;
    short m_value0a;
};
// GUESS: name. The early return keeps the two flag tests separate.
inline int MobIsMarked(unsigned int flags) {
    if ((flags & 0x10) == 0) {
        return 0;
    }
    if ((flags & 0x80) != 0) {
        return 0;
    }
    return 1;
}
// A shot the fighter aims at (GUESS: names).
struct MobShotTarget {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13();
    virtual int vf14();
};
// The command that runs, inside Command.
struct MobCommandRun {
    unsigned char m_pad000[0xd50];
    const void* m_based50;
    unsigned char m_padd58[0x150];
    const void* m_tableea8;
    const void* m_entryeb0;
};
// The helpers vf14 makes, by where the fighter keeps them.
struct MobNew9D8 {
    explicit MobNew9D8(Mob* mob);  // sub_140115250
    unsigned char m_data[0xa48];
};
struct MobNew9F0 {
    explicit MobNew9F0(Mob* mob);  // sub_1401057a0
    unsigned char m_data[0x38];
};
struct MobNew9F8 {
    explicit MobNew9F8(Mob* mob);  // sub_140105760
    unsigned char m_data[0x38];
};
struct MobNewA00 {
    explicit MobNewA00(Mob* mob);  // sub_140101e80
    unsigned char m_data[0x3a0];
};
struct MobNew11A8 {
    explicit MobNew11A8(Mob* mob);  // 0x14011c740
    unsigned char m_data[0xd8];
};
struct MobNew11B8 {
    MobNew11B8();  // sub_1402a0790
    unsigned char m_data[0x10];
};
struct MobNew11C0 {
    explicit MobNew11C0(Mob* mob);  // sub_140114e60
    unsigned char m_data[0x78];
};
struct MobStateFinishData {
    MobStateFinishData() {
        std::memset(this, 0, sizeof(*this));
        m_type00 = 0x22;
        m_subType01 = 0x29;
    }
    unsigned char m_type00;
    unsigned char m_subType01;
    signed char m_index02;
    unsigned char m_pad03;
    int m_value04;
    short m_by08;
    short m_cast0a;
    short m_event0c;
    short m_pad0e;
};

// Record of the motions that go with an ultimate skill (0xb4 bytes; GUESS: names).
struct MobUltMotions {
    char m_code00[0xa0];
    short m_modelsa0[8];  // models with motions of their own, -1 for none
    unsigned char m_padb0[0x04];
};
const MobUltMotions* MobFindUltMotions(const void* table, const void* skill);  // sub_1400c8390 (GUESS: name)
struct MobSkillSetRecord {
    unsigned char m_pad00[0x08];
    short m_skills08[9];
};
const MobSkillSetRecord* MobFindSkillSet(const void* table, int chara, int costume, int index);  // nt_ki_blast_type_1402C5870
// Where a layer of the body's motion is.
struct MobMotionState {
    int m_motion00;
    float m_rate04;
    int m_value08;
    float m_blend0c;
    int m_value10;
};
struct MobLayerMotion {
    int m_on00;
    MobMotionState m_state04;
    float m_frame18;
};
struct MobBodyPose {
    float m_values[10];
};
// Hands the body of one fighter the motions it needs against another.
struct MobShareMotion {
    MobBattleSys** m_sys;
    void Share(int from, int to);  // sub_1400c01b0
};
struct MobDeletable {
    virtual ~MobDeletable();
};
template <class T>
__forceinline void MobRelease(T*& object) {
    if (object != nullptr) {
        delete reinterpret_cast<MobDeletable*>(object);
        object = nullptr;
    }
}
template <class T>
__forceinline void MobDestroy(T*& object) {
    T* old = object;
    if (old != nullptr) {
        delete old;
        object = nullptr;
    }
}
__forceinline void MobRaise(float& value, float frames) {
    if (frames < 0.0f) {
        value = -1.0f;
    } else if (frames > value) {
        value = frames;
    }
}

// The fighter of a slot, or null.
inline Mob* MobOfSlot(int index) {
    MobBattleSys* sys = g_mob_battle_sys;
    return sys != nullptr ? sys->GetMob(index) : nullptr;
}

static const int s_skill_types[9] = {0, 0, 0, 0, 1, 1, 2, 4, 5};

// [28] 0x1400c7fe0
float Mob::vf28() {
    float value = static_cast<float>(m_stats0b0.m_base78);
    int state = m_sub11d0.m_state3f0;
    int awoken = 0;
    int level = -1;
    if (state == 0x12 || state == 0x33) {
        int index = -1;
        int bacId = m_sub11d0.m_bacId0b8;
        if (bacId >= g_mob_skill_bac_bases[0]) {
            for (int i = 0; i < 9; ++i) {
                if (bacId < g_mob_skill_bac_bases[i]) {
                    break;
                }
                index = i;
            }
        }
        if (static_cast<unsigned int>(index) <= 8 && s_skill_types[index] >= 0) {
            awoken = 1;
            MobAwokenSkill* skill = m_sub11d0.FindAwokenSkill();
            if (skill != nullptr) {
                level = skill->m_level36;
            }
            switch (level) {
            case 1:
            case 10:
                value = static_cast<float>(m_stats0b0.m_awoken84);
                break;
            default:
                value = static_cast<float>(m_stats0b0.m_awoken80);
                break;
            }
        }
        float rate = m_stats0b0.Func17E80(m_index44);
        if (awoken) {
            switch (level) {
            case 1:
            case 10:
                rate = m_stats0b0.Func18350(m_index44);
                break;
            default:
                rate = m_stats0b0.Func181B0(m_index44);
                break;
            }
        }
        value *= rate;
    }
    if (m_flags64 & 0x10) {
        value *= g_mob_rate_holder->Get()->m_rateac;
    }
    return value * m_sub2328.m_scale24;
}

// [29] 0x1400c8130
float Mob::vf29() {
    float value = static_cast<float>(m_stats0b0.m_base7c);
    int state = m_sub11d0.m_state3f0;
    int awoken = 0;
    int level = -1;
    if (state == 0x12 || state == 0x33) {
        int index = -1;
        int bacId = m_sub11d0.m_bacId0b8;
        if (bacId >= g_mob_skill_bac_bases[0]) {
            for (int i = 0; i < 9; ++i) {
                if (bacId < g_mob_skill_bac_bases[i]) {
                    break;
                }
                index = i;
            }
        }
        if (static_cast<unsigned int>(index) <= 8 && s_skill_types[index] >= 0 && s_skill_types[index] != 4) {
            awoken = 1;
            MobAwokenSkill* skill = m_sub11d0.FindAwokenSkill();
            if (skill != nullptr) {
                level = skill->m_level36;
            }
            switch (level) {
            case 1:
            case 10:
                value = static_cast<float>(m_stats0b0.m_awoken84);
                break;
            default:
                value = static_cast<float>(m_stats0b0.m_awoken80);
                break;
            }
        }
        float rate = m_stats0b0.Func18010(m_index44);
        if (awoken) {
            switch (level) {
            case 1:
            case 10:
                rate = m_stats0b0.Func18350(m_index44);
                break;
            default:
                rate = m_stats0b0.Func181B0(m_index44);
                break;
            }
        }
        value *= rate;
    }
    if (m_flags64 & 0x10) {
        value *= g_mob_rate_holder->Get()->m_rateac;
    }
    return value * m_sub2328.m_scale24;
}

// [79] 0x1400c9910
int Mob::vf79(float damage, Mob* attacker, int arg3, int arg4, int arg5) {
    switch (GetControlKind()) {
    case 2:
    case 3:
        return 1;
    }
    if (IsGuarded()) {
        return 1;
    }
    if (!(damage > 0.0f)) {
        damage = 0.0f;
    }
    if ((m_flags58 & 0x40) != 0 && g_mob_battle_sys != nullptr &&
        g_mob_battle_sys->GetPlayer(m_index44)->m_chara194 != 0x340) {
        damage *= 1.25f;
    }
    if (m_sub1fd0.m_track300 == 1) {
        m_sub1fd0.m_damage304 += damage;
    }
    m_stats0b0.m_hp0bc -= damage;
    if (!(m_stats0b0.m_hp0bc >= 0.0f)) {
        m_stats0b0.m_hp0bc = 0.0f;
    }
    return 1;
}

// [03] 0x1400d5b10: drop every reference to |mob| (GUESS: called when a mob leaves).
void Mob::vf03(Mob* mob) {
    if (mob == nullptr) {
        return;
    }
    if (mob == this) {
        m_list6678.Clear();
        if (m_bad_status.m_obj210 != nullptr) {
            m_bad_status.m_obj210->Reset();
        }
        m_sub6430.m_flag164 = 0;
    }
    if (m_link1e20[0] == mob) {
        m_link1e20[0] = nullptr;
    }
    if (m_link1e20[1] == mob) {
        m_link1e20[1] = nullptr;
    }
    if (m_link1e20[2] == mob) {
        m_link1e20[2] = nullptr;
    }
    for (MobLink* link = m_sub1d40.m_begin; link != m_sub1d40.m_end; ++link) {
        if (link->m_mob == mob) {
            link->m_id = -1;
            link->m_mob = nullptr;
        }
    }
    int index = mob->m_index44;
    if (static_cast<unsigned int>(index) <= 13) {
        m_arr2358[index].Forget(mob);
        m_arr2518[index].Forget(mob);
        m_count26d8[index] = 0;
        m_comboDamageBy1e54[index] = 0.0f;
    }
    m_sub1fd0.Forget(mob);
    MobRelation* relation = m_bad_status.m_relation1e8;
    if (relation == nullptr) {
        relation = &g_mob_default_relation;
    }
    relation->Forget(this, mob);
    m_sub_a10.Forget(mob);
    m_sub_b10.Forget(mob);
    m_sub11d0.Forget(static_cast<unsigned short>(mob->m_index44));
}

// [22] 0x1400d65a0
void Mob::vf22() {
    MobObj11A8* obj = m_bad_status.m_obj1f8;
    if (obj != nullptr) {
        for (int i = 0; i < 13; ++i) {
            int value = 0;
            obj->Func11CD40(i, 0, &value, -1);
        }
        obj->Func11CCB0();
    }
    int id;
    if (vf62()) {
        id = 0xf;
    } else {
        id = 1;
    }
    ChangeState(id);
    PlayAction(0);
    MobBodyAnim* anim = m_body4d8->vf104(-1);
    if (anim != nullptr) {
        anim->m_value7c = 1.0f;
    }
    m_obj9d8->Func17440();
    m_obj9d8->Func17480();
    m_obj9d8->Func17710();
    m_obj9d8->Func17540();
    m_obj9d8->Func176C0();
    m_obj9d8->Func17610();
    m_obj9d8->Func17380();
    MobSetValueInRange(0x24, 0xaf, 10);
    MobFunc364130(2, 0);
    m_flags78 &= ~0x300u;
    if (m_owned4e0 != nullptr) {
        m_flags78 &= ~1u;
        m_owned4e0->Deactivate();
    }
    g_mob_vfx_system->Func963930(&m_vfx9e0, 0xffffffff, -1);
    g_mob_vfx_system2->Func79C2E0(&m_vfx9e0);
    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
        m_vfx9e0.m_obj20->Func102950();
        m_vfx9e0.m_obj20->Func102810();
    }
    if (!vf62()) {
        ResetMovement();
        MobBody* body = m_body4d8;
        for (int i = 0; i < 7; ++i) {
            m_motion1cb0[i] = 0.0f;
        }
        m_dir1cd0.Set(Eva::EmVector(0.0f, 0.0f, -1.0f, 0.0f));
        m_value1ce0 = 0.5f;
        m_value1ce4 = 0;
        m_value1ce8 = 0;
        if (body != nullptr) {
            body->SetRotation(Eva::EmMathConst::qIdentity);
        }
    }
    m_value1cec = 0;
    m_sub1cf0.Reset();
    m_sub1d04.Reset();
    if (m_sub1fd0.m_slot_count2e8 != 0) {
        for (MobSub1FD0::Slot& slot : m_sub1fd0.m_slots240) {
            slot.m_lo = 0;
            slot.m_hi = 0;
            slot.m_id = -1;
        }
        m_sub1fd0.m_slot_count2e8 = 0;
        m_sub1fd0.m_id2ec = -1;
    }
    m_sub1fd0.m_value230 = 0;
    m_sub1fd0.m_id234 = -1;
    m_sub1fd0.m_ptr238 = nullptr;
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    m_state4e8->Func1F63B0();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A08C0();
    }
    if ((m_flags68 & 4) != 0) {
        m_flags68 &= ~4u;
    }
    if ((m_flags68 & 0x10) != 0) {
        m_flags68 &= ~0x10u;
    }
    if ((m_flags68 & 8) != 0) {
        m_flags68 &= ~8u;
    }
    if ((m_flags68 & 2) != 0) {
        m_flags68 &= ~2u;
    }
    if ((m_flags68 & 1) != 0) {
        m_flags68 &= ~1u;
    }
    if ((m_flags68 & 0x20) != 0) {
        m_flags68 &= ~0x20u;
    }
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Reset();
    }
    m_sub6430.m_flag164 = 0;
    if ((m_flags60 & 4) != 0) {
        g_mob_link_system->Release(m_sub6430.m_id218, m_sub6430.m_id21c, this,
                                   m_sub6430.m_value220, 0.0f);
    }
    m_flags60 &= ~4u;
    m_sub6430.m_id218 = -1;
    m_sub6430.m_id21c = -1;
    m_sub6430.m_value220 = 0.0f;
    m_sub6430.m_value224 = 0;
    m_sub6430.m_super228 = 0;
    m_sub6430.m_ultimate22c = 0;
    switch (GetControlKind()) {
    case 1:
    case 3:
        m_state4e8->Func40(0.0f, 0.0f);
        break;
    }
}

// [23] 0x1400d63b0 (GUESS: reset to the initial battle state)
void Mob::vf23() {
    int id;
    if (vf62()) {
        id = 0xf;
    } else {
        id = 1;
    }
    ChangeState(id);
    m_obj9d8->Func17440();
    m_obj9d8->Func17480();
    m_obj9d8->Func17710();
    m_obj9d8->Func17540();
    m_obj9d8->Func176C0();
    m_obj9d8->Func17610();
    m_obj9d8->Func17380();
    MobSetValueInRange(0x24, 0xaf, 10);
    m_flags78 &= ~0x300u;
    if (m_owned4e0 != nullptr) {
        m_flags78 &= ~1u;
        m_owned4e0->Deactivate();
    }
    g_mob_vfx_system->Func963930(&m_vfx9e0, 0xffffffff, -1);
    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
        m_vfx9e0.m_obj20->Func102950();
        m_vfx9e0.m_obj20->Func102810();
    }
    m_value1cec = 0;
    m_sub1cf0.Reset();
    m_sub1d04.Reset();
    if (m_sub1fd0.m_slot_count2e8 != 0) {
        for (MobSub1FD0::Slot& slot : m_sub1fd0.m_slots240) {
            slot.m_lo = 0;
            slot.m_hi = 0;
            slot.m_id = -1;
        }
        m_sub1fd0.m_slot_count2e8 = 0;
        m_sub1fd0.m_id2ec = -1;
    }
    m_sub1fd0.m_value230 = 0;
    m_sub1fd0.m_id234 = -1;
    m_sub1fd0.m_ptr238 = nullptr;
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    m_state4e8->Func1F63B0();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A08C0();
    }
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Reset();
    }
}

// GUESS: name. The early returns keep the two flag tests separate (a single
// && chain becomes one masked compare).
inline int MobCanResetBody(unsigned int flags) {
    if ((flags & 0x10) == 0) {
        return 0;
    }
    if ((flags & 1) == 0) {
        return 0;
    }
    return g_mob_battle_sys != nullptr && g_mob_battle_sys->m_value6f28 == 0;
}

// [19] 0x1400d5810
void Mob::vf19() {
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    m_obj9d8->Func17440();
    m_obj9d8->Func17480();
    m_obj9d8->Func17710();
    m_obj9d8->Func17540();
    m_obj9d8->Func176C0();
    m_obj9d8->Func17610();
    m_obj9d8->Func17380();
    MobSetValueInRange(0x24, 0xaf, 10);
    SetGrounded();
    ChangeState(0);
    PlayAction(0);
    m_flags78 |= 0x300;
    m_vfx9e0.m_obj20->Func102800();
    m_sub1d04.m_value1c = 0x39;
    m_sub1d28.Clear();
    Func0E5510();
    if (m_owned4e0 != nullptr) {
        m_flags78 |= 1;
        m_owned4e0->vf09();
        m_owned4e0->vf05();
    }
    if (!vf62()) {
        ResetMovement();
        Func0E6090();
    }
    m_value1cec = 0;
    Func0E5260();
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    if (m_sub1fd0.m_count314 > 0) {
        m_sub1fd0.m_count314 = 0;
        m_body4d8->vf43();
    }
    if (MobCanResetBody(m_stats0b0.m_flags00)) {
        switch (m_sub1fd0.m_kind31c) {
        case 7:
        case 8:
        case 9:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 32:
        case 33:
        case 34:
        case 38:
            break;
        default:
            RevertForm(1, 0);
            SetDefaultBody(0);
            break;
        }
    }
    g_mob_vfx_system->Func963930(&m_vfx9e0, 5, -1);
    g_mob_vfx_system2->Func79C2E0(&m_vfx9e0);
    m_state4e8->Func1F63B0();
    m_flags54 &= ~4u;
    m_flags70 &= 0xff557ff8;
    m_value273c = 0;
    m_value2810 = 0;
    m_value2814 = 1.0f;
    m_value2830 = 1.0f;
    m_value2834 = 0;
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Func114F70();
    }
    if ((m_flags60 & 4) != 0) {
        g_mob_link_system->Release(m_sub6430.m_id218, m_sub6430.m_id21c, this,
                                   m_sub6430.m_value220, 0.0f);
    }
    m_flags60 &= ~4u;
    m_sub6430.m_id218 = -1;
    m_sub6430.m_id21c = -1;
    m_sub6430.m_value220 = 0.0f;
    m_sub6430.m_value224 = 0;
    m_sub6430.m_super228 = 0;
    m_sub6430.m_ultimate22c = 0;
}

// [20] 0x1400d6170
void Mob::vf20() {
    m_flags78 &= ~0x10u;
    m_state4e8->Reset(1);
    int id;
    if (vf62() && (m_flags60 & 0x400) != 0) {
        id = 0x54;
    } else if (vf62()) {
        id = 0xf;
    } else {
        id = 1;
    }
    ChangeState(id);
    m_flags78 &= ~0x300u;
    if (m_owned4e0 != nullptr) {
        m_flags78 &= ~1u;
        m_owned4e0->Deactivate();
    }
    if (m_bad_status.m_hook1f0 != nullptr) {
        m_bad_status.m_hook1f0->vf01();
    }
    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
        m_vfx9e0.m_obj20->Func102950();
        m_vfx9e0.m_obj20->Func102810();
    }
    if (!vf62()) {
        ResetMovement();
        Func0E6090();
    }
    m_value1cec = 0;
    m_sub1cf0.Reset();
    m_sub1d04.Reset();
    Func0E5260();
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    m_state4e8->Func1F63B0();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A08C0();
    }
    if (m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
    m_flags54 &= ~4u;
    m_flags70 &= 0xff557ff8;
    m_value273c = 0;
    m_value2834 = 0;
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Func115040();
    }
    if ((m_flags60 & 4) != 0) {
        g_mob_link_system->Release(m_sub6430.m_id218, m_sub6430.m_id21c, this,
                                   m_sub6430.m_value220, 0.0f);
    }
    m_flags60 &= ~4u;
    m_sub6430.m_id218 = -1;
    m_sub6430.m_id21c = -1;
    m_sub6430.m_value220 = 0.0f;
    m_sub6430.m_value224 = 0;
    m_sub6430.m_super228 = 0;
    m_sub6430.m_ultimate22c = 0;
}

// [21] 0x1400d5f40
void Mob::vf21() {
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    SetGrounded();
    ChangeState(0);
    PlayAction(0);
    MobBodyAnim* anim = m_body4d8->vf104(-1);
    if (anim != nullptr) {
        anim->m_value7c = 1.0f;
    }
    m_flags78 |= 0x300;
    m_vfx9e0.m_obj20->Func102800();
    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
        m_vfx9e0.m_obj20->Func102950();
        m_vfx9e0.m_obj20->Func102810();
    }
    m_sub1d04.m_value1c = 0x39;
    m_sub1d28.Clear();
    Func0E5510();
    if (m_owned4e0 != nullptr) {
        m_owned4e0->vf05();
    }
    ResetMovement();
    MobBody* body = m_body4d8;
    for (int i = 0; i < 7; ++i) {
        m_motion1cb0[i] = 0.0f;
    }
    m_dir1cd0.Set(Eva::EmVector(0.0f, 0.0f, -1.0f, 0.0f));
    m_value1ce0 = 0.5f;
    m_value1ce4 = 0;
    m_value1ce8 = 0;
    if (body != nullptr) {
        body->SetRotation(Eva::EmMathConst::qIdentity);
    }
    m_value1cec = 0;
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    if (m_sub1fd0.m_count314 > 0) {
        m_sub1fd0.m_count314 = 0;
        m_body4d8->vf43();
    }
    m_stats0b0.m_flags00 |= 0x20;
    m_state4e8->Func1F63B0();
    m_flags54 &= ~4u;
    m_flags70 &= 0xff557ff8;
    m_value273c = 0;
    m_value2834 = 0;
    m_sub6430.m_flag164 = 0;
    if ((m_flags60 & 4) != 0) {
        g_mob_link_system->Release(m_sub6430.m_id218, m_sub6430.m_id21c, this,
                                   m_sub6430.m_value220, 0.0f);
    }
    m_flags60 &= ~4u;
    m_sub6430.m_id218 = -1;
    m_sub6430.m_id21c = -1;
    m_sub6430.m_value220 = 0.0f;
    m_sub6430.m_value224 = 0;
    m_sub6430.m_super228 = 0;
    m_sub6430.m_ultimate22c = 0;
}

// [61] 0x1400c7000
void Mob::vf61() {
    MobBattleObj4AB8* obj = MobGetBattleObj4AB8();
    if (obj != nullptr && obj->Func66A20(this)) {
        obj->Func66270(this);
        return;
    }
    if (!vf62()) {
        int index = GetLinkIndex();
        if (index < 0 && m_sub_a10.m_mob10 != nullptr) {
            index = m_sub_a10.m_mob10->m_index44;
        }
        Mob* mob = m_sub_b10.Func107520();
        if (mob != nullptr) {
            index = mob->m_index44;
        }
        int kind = 0;
        MobQuestChara* chara = MobFindQuestChara(this);
        if (chara != nullptr) {
            if (chara->m_value358 == 0) {
                kind = 1;
            } else if (MobQuestFunc818A20(chara->Func7DE420())) {
                kind = 2;
            }
        }
        g_mob_battle_stats->Report(m_index44, kind, index);
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys != nullptr && xv2p_ProtectIsGbbMode() && sys->Func155F70()) {
            sys->m_subd5e0.Func1A2DA0(index, m_index44, kind);
        }
    }
    if (!vf62()) {
        ++m_sub6430.m_flag164;
        if (m_sub6430.m_flag164 >= 100) {
            m_sub6430.m_flag164 = 100;
        }
    }
    if (!vf62() && g_mob_battle_sys != nullptr) {
        g_mob_battle_sys->Func157D70(m_index44);
    }
    if (!vf62() && xv2p_ProtectIsGbbMode()) {
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys != nullptr && sys->Func155F70()) {
            int index = GetLinkIndex();
            sys->m_subd5e0.Func1A0FC0(m_index44, index, m_stats0b0.m_values314);
            for (int i = 0; i < 7; ++i) {
                m_stats0b0.m_values314[i] = 0;
            }
            m_value66a8 = 0;
        }
    }
    m_flags54 |= 8;
    if (m_bad_status.m_obj200 != nullptr) {
        m_bad_status.m_obj200->Func101A30(this);
    }
    if (xv2p_ProtectIsGbbMode()) {
        MobQuestChara* chara = MobFindQuestChara(this);
        if (chara != nullptr) {
            chara->m_value3f4 = MobQuestFunc814DA0(m_sub1fd0.m_kind31c);
        }
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && !sys->Func156360()) {
        if ((!sys->Func156500() && !sys->Func156190()) || g_mob_training == nullptr ||
            !g_mob_training->Func278550(m_index44)) {
            float value = m_stats0b0.m_value50;
            RevertForm(1, 0);
            m_stats0b0.m_value50 = value;
        }
    }
    m_flags64 &= ~0x20u;
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    m_flags68_lo = 0;
    if (obj != nullptr) {
        obj->Func65910(this);
    }
    m_sub1fd0.Func10F740();
    if (g_mob_battle_sys != nullptr) {
        g_mob_battle_sys->Func153AC0(m_index44);
    }
    if (xv2p_ProtectIsGbbMode()) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->vf47();
        }
    }
}

// [39] 0x1400d4730
void Mob::vf39(float seconds) {
    if (Common::IsRenderRate30()) {
        seconds = m_seconds7c;
    }
    int frames = static_cast<int>(Common::GetNominalFrameRate() * seconds * 65536.0f);
    m_sub11d0.Invoke(&MobSub11D0::vf08);
    m_sub11d0.Invoke(&MobSub11D0::vf27);
    m_sub11d0.Invoke(&MobSub11D0::vf34);
    if ((m_flags54 & 0x2000) != 0) {
        if (m_owned4e0 != nullptr) {
            Func0E04D0();
            int step = frames;
            m_owned4e0->vf06(&step);
        }
    } else {
        if (m_owned4e0 != nullptr) {
            if ((m_flags78 & 1) != 0 || vf65()) {
                m_owned4e0->vf09();
            } else {
                m_owned4e0->Deactivate();
            }
        }
        m_sub11d0.Invoke(&MobSub11D0::vf21);
        m_sub11d0.Invoke(&MobSub11D0::vf23);
        m_sub11d0.Invoke(&MobSub11D0::vf06);
        m_sub11d0.Invoke(&MobSub11D0::vf32);
        m_sub11d0.Invoke(&MobSub11D0::vf18);
        m_sub11d0.Invoke(&MobSub11D0::vf19);
        m_sub11d0.Invoke(&MobSub11D0::vf28);
        m_sub11d0.Invoke(&MobSub11D0::vf31);
        m_sub11d0.Invoke(&MobSub11D0::vf33);
        m_sub11d0.Invoke(&MobSub11D0::vf40);
        if (m_owned4e0 != nullptr && m_body4d8 != nullptr) {
            MobBody* body = m_body4d8;
            if ((m_flags78 & 1) == 0) {
                unsigned int on = m_flags58 & 0x40000000;
                if (m_owned4e0->m_valueF0 != 0) {
                    if (on == 0) {
                        body->vf53(1, 0);
                        m_flags58 |= 0x40000000;
                    }
                } else if (on != 0) {
                    body->vf53(0, 0);
                    m_flags58 &= ~0x40000000u;
                }
            } else {
                body->vf53(0, 0);
                m_flags58 &= ~0x40000000u;
            }
        }
        if (m_owned4e0 != nullptr) {
            Func0E04D0();
            int step = frames;
            m_owned4e0->vf06(&step);
        }
    }
}

namespace {

// Kind of knockout by skill slot, for the battle statistics.
const int kKnockoutKinds[9] = {0, 0, 0, 0, 1, 1, 2, 4, 5};

// Kinds above 2 count as 0.
inline int ClampHitKind(unsigned int kind) {
    if (kind < 3) {
        return kind;
    }
    return 0;
}
struct MobPair {
    Mob* m_mobs[2];
};

// First follow-up of the command that is running.
inline BcmEntry* GetNextCommand(Command* command) {
    BcmEntry* current = command != nullptr ? command->m_curBcmNodeDA8 : nullptr;
    if (current != nullptr && command->m_curBcmFileDA0 != nullptr) {
        return command->m_curBcmFileDA0->ResolveOffset(current->m_childOffset34);
    }
    return nullptr;
}

}  // namespace

// 0x1400c0c50
void Mob::AddDamageTaken(int index, float damage) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    float* values = reinterpret_cast<float*>(m_stats0b0.m_values314);
    if (index < 6) {
        values[index] += damage;
    } else {
        values[6] += damage;
    }
}

// 0x1400c6ae0
int Mob::Damage(float damage, float recoverRate, int clearRecoverable, int keepAlive, int noCombo, int byHit) {
    int counted = 0;
    MobPair attackers = {{nullptr, nullptr}};
    damage = damage > 0.0f ? damage : 0.0f;
    if (byHit != 0) {
        Mob* attacker = m_sub_a10.m_mob10;
        Mob* target = m_sub_a10.m_mob20;
        attackers.m_mobs[0] = attacker;
        if (attacker != nullptr) {
            g_mob_battle_stats->Func178940(attacker->m_index44, damage);
        }
        if (target != nullptr && damage > 0.0f) {
            g_mob_battle_stats->Func177F10(target->m_index44);
            counted = 1;
        }
        if (attacker != nullptr && target != nullptr) {
            if (ClampHitKind(m_sub_a10.m_kind40) == 0) {
                g_14157f958->Func7F9670(target->GetEventId(), attacker->GetEventId(), damage);
            }
            if (m_sub_a10.m_kind40 == 1) {
                g_14157f958->Func7F9670(target->GetEventId(), attacker->GetEventId(), damage);
            }
        }
        if (MobFunc120520(this)) {
            MobPair pair = {m_sub_b10.Func107470(), m_sub_b10.Func1074A0()};
            Mob* victim = m_sub_b10.Func1074E0();
            Mob** it = pair.m_mobs;
            for (int i = 0; i < 2; ++i, ++it) {
                Mob* mob = *it;
                if (mob != nullptr) {
                    g_mob_battle_stats->Func178940(mob->m_index44, damage);
                    if (victim != nullptr) {
                        if (ClampHitKind(m_sub_a10.m_kind40) == 0) {
                            g_14157f958->Func7F9670(mob->GetEventId(), victim->GetEventId(), damage);
                        }
                        if (m_sub_a10.m_kind40 == 1) {
                            g_14157f958->Func7F9670(mob->GetEventId(), victim->GetEventId(), damage);
                        }
                    }
                }
            }
            if (victim != nullptr && damage > 0.0f) {
                g_mob_battle_stats->Func177F10(victim->m_index44);
                counted = 1;
            }
            attackers.m_mobs[0] = pair.m_mobs[0];
            attackers.m_mobs[1] = pair.m_mobs[1];
        }
    }

    damage *= (m_stats0b0.m_flags00 & 0x10) != 0 ? m_stats0b0.m_damageScale44 : 1.0f;
    Mob* link = m_link1e20[0];
    m_lastDamage1e4c = damage;
    if (m_comboCount1e8c >= 1) {
        m_comboDamage1e50 += damage;
        if (link != nullptr) {
            m_comboDamageBy1e54[static_cast<unsigned int>(link->m_index44)] += damage;
        }
    } else {
        m_comboDamage1e50 = damage;
        if (link != nullptr) {
            m_comboDamageBy1e54[static_cast<unsigned int>(link->m_index44)] = damage;
        }
    }

    Mob* attacker1 = attackers.m_mobs[0];
    Mob* attacker2 = attackers.m_mobs[1];
    if (counted != 0 && noCombo == 0) {
        m_flags54 |= 2;
        ++m_comboCount1e8c;
        m_comboMob1e90 = attacker1;
        if (attacker1 != nullptr) {
            g_mob_battle_stats->Func177A90(attacker1->m_index44, m_comboCount1e8c);
        }
        if (attacker2 != nullptr) {
            g_mob_battle_stats->Func177A90(attacker2->m_index44, m_comboCount1e8c);
        }
    }

    int mode = GetControlKind();
    if (mode == 2 || mode == 3) {
        return 1;
    }
    mode = GetControlKind();
    if (mode != 2 && mode != 3) {
        float lost = damage > 0.0f ? damage : 0.0f;
        m_stats0b0.m_value50 -= lost;
        if (clearRecoverable != 0) {
            m_stats0b0.m_recoverable058 = 0.0f;
        }
        if (m_stats0b0.m_value50 < 0.0f) {
            m_stats0b0.m_value50 = 0.0f;
            m_stats0b0.m_recoverable058 = 0.0f;
        } else {
            m_stats0b0.m_recoverable058 += lost * recoverRate;
        }
        if (m_sub1d04.m_value18 > 0.0f) {
            float least = m_stats0b0.m_factor054 * 0.01f * m_sub1d04.m_value18;
            if (m_stats0b0.m_value50 <= least) {
                m_stats0b0.m_value50 = least;
                m_stats0b0.m_recoverable058 = 0.0f;
            }
        }
    }

    if (xv2p_ProtectIsGbbMode() && !vf62()) {
        if (byHit != 0) {
            if (attacker1 != nullptr) {
                AddDamageTaken(attacker1->m_index44, damage);
                g_14157f950->Request(attacker1->m_index44, damage);
            }
            if (attacker2 != nullptr) {
                AddDamageTaken(attacker2->m_index44, damage);
                g_14157f950->Request(attacker2->m_index44, damage);
            }
        } else if (m_link1e20[0] != nullptr) {
            AddDamageTaken(m_link1e20[0]->m_index44, damage);
            g_14157f950->Request(m_link1e20[0]->m_index44, damage);
        }
    }

    if (m_stats0b0.m_value50 <= 0.0f) {
        if (keepAlive == 0 && (m_flags78 & 4) == 0) {
            int wasDown = vf62();
            vf61();
            if (wasDown == 0 && vf62()) {
                OnKnockedOut();
            }
        } else {
            m_stats0b0.m_value50 = 0.1f;
        }
    }

    if (xv2p_ProtectIsGbbMode()) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            int player = -1;
            MobQuestChara* chara = MobFindQuestChara(m_link1e20[0]);
            if (chara != nullptr) {
                player = chara->Func7DE420();
            }
            cast->vf44(player, damage, keepAlive);
        }
    }
    return 1;
}

inline const MobSkillOverride* GetSkillOverride(const MobSub6430& sub) {
    if (sub.m_overridden16c != 0) {
        return reinterpret_cast<const MobSkillOverride*>(sub.m_override170);
    }
    return nullptr;
}

// Skill slot of the buffered command, or -1.
inline int GetCommandSlot(const Command* command) {
    unsigned int slot = (command->m_bufferedResultEA0.m_flags00 >> 8) & 0xf;
    if (slot != 0) {
        return slot - 1;
    }
    return -1;
}

inline int Mob::GetUsedSkillSlot() const {
    return GetSkillOverride(m_sub6430) != nullptr
               ? reinterpret_cast<const MobSkillOverride*>(m_sub6430.m_override170)->m_slot70
               : GetCommandSlot(reinterpret_cast<const Command*>(m_state4e8));
}

inline int IsPlayerIndex(MobLocalPlayers* players, int index) { return players->Func92050() == index; }

// 0x1400e6de0
void Mob::OnKnockedOut() {
    int attacker = -1;
    Mob* mob = m_sub_a10.m_mob10;
    if (mob == nullptr) {
        mob = m_sub_b10.Func107520();
    }
    if (mob == nullptr) {
        mob = m_link1e20[0];
    }
    if (mob != nullptr) {
        attacker = mob->m_index44;
    }

    Mob* winner = nullptr;
    if (attacker >= 0) {
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys != nullptr && static_cast<unsigned int>(attacker) < 14) {
            winner = sys->m_mobs3a58[attacker];
        }
    }
    if (winner != nullptr && g_mob_battle_sys != nullptr && IsPlayerIndex(g_mob_battle_sys->GetLocalPlayers(), winner->m_index44)) {
        int slot = winner->GetUsedSkillSlot();
        if (slot != -1 && static_cast<unsigned int>(slot) <= 8) {
            int skill = -1;
            const MobSkillInfo* info = winner->GetSkillInfo(slot);
            if (info != nullptr) {
                skill = info->m_id0a;
            }
            g_mob_battle_stats->Func177C30(winner->m_index44, kKnockoutKinds[slot], skill);
        }
    }

    if (xv2p_ProtectIsGbbMode()) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->OnKnockedOut(attacker);
        }
    }

    if (g_mob_network->Func1FDA40() == 0) {
        if (winner != nullptr) {
            winner->Func0E6FC0(this);
            m_knockedOutBy1fc8 = attacker;
        }
        int side = 0;
        switch (g_mob_battle_sys->GetPlayerSigned(m_index44)->m_side0f8) {
        case 0:
        case 1:
            side = 0;
            break;
        case 2:
            side = -1;
            break;
        }
        g_mob_battle_sys->GetKoCounter()->Func17AA60(side + 1);
    } else {
        m_flags70 |= 0x10;
    }
}

// 0x1400df7b0
int Mob::Func0DF7B0(MobHitEntry* entry, MobHitList* list, MobHitRecord* record, int index,
                    int* out1, float* out2, int* code, int* out4, int* out5) {
    (void)list;
    (void)index;
    switch (*code) {
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x1c:
    case 0x1e:
        return 0;
    }
    if (m_sub11d0.m_state3f0 == 0x30 || m_sub11d0.m_state3f0 == 0x51) {
        return 0;
    }
    if (vf77(-1) == 8) {
        *out1 = 0;
        *out2 = 0.0f;
        *code = 0;
        *out4 = 1;
        return 1;
    }
    if (m_mode40 == 1 || m_mode40 == 2 || (m_mode40 == 3 && !Func0BAE60() && !Func0BA9E0())) {
        *code = 0;
        *out4 = 1;
        return 1;
    }
    if (m_sub1fd0.m_kind31c == 0xc) {
        *out1 = 0;
        *out2 = 0.0f;
        *code = 0;
        *out4 = 1;
        return 1;
    }

    *out5 = 0;
    if (vf77(-1) == 6 || vf77(-1) == 7) {
        BcmEntry* next = GetNextCommand(reinterpret_cast<Command*>(m_state4e8));
        int isStrike = 0;
        if (Hit::GetHitLayerCategory(record->m_attackerLayer38) == 0) {
            isStrike = 1;
        }
        int isShot = 0;
        if (Hit::GetHitLayerCategory(record->m_attackerLayer38) == 1) {
            isShot = 1;
        }
        if (next != nullptr) {
            if ((next->m_cancelFlags18 & 0x10000) != 0 && isShot != 0) {
                return 0;
            }
            if ((next->m_cancelFlags18 & 0x20000) != 0 && isStrike != 0) {
                return 0;
            }
        }
        *out5 = 1;
    }

    if ((m_flags5c & 0x1000) != 0) {
        if (*code == 1) {
            *out1 = 0;
            *out2 = 0.0f;
            *out4 = 1;
            return 0;
        }
        if (*code == 2) {
            *out1 = 0;
            *out2 = 0.0f;
            *code = 1;
            *out4 = 1;
            return 0;
        }
    }
    if ((entry->m_flags64 & 0x8000000) != 0 &&
        (vf77(-1) == 2 || vf77(-1) == 5 || vf77(-1) == 0x15 || vf77(-1) == 0x14)) {
        return 0;
    }
    if (!((vf77(-1) >= 1 && vf77(-1) <= 7) || vf77(-1) == 0xf || vf77(-1) == 0x10 || vf77(-1) == 0x19 ||
          vf77(-1) == 0x11 || vf77(-1) == 0x12 || vf77(-1) == 0x13 || vf77(-1) == 0x14 || vf77(-1) == 0x15 ||
          vf77(-1) == 0x16 || vf77(-1) == 0x17 || vf77(-1) == 0x18)) {
        return 0;
    }

    switch (vf77(-1)) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 0x13:
    case 0x15:
        *out1 = 0;
        *out2 = 1.0f;
        break;
    }

    int reacts = 0;
    switch (vf77(-1)) {
    case 0x10:
    case 0x19:
        reacts = *code != 0xa;
        break;
    case 2:
    case 0x14:
        if (*code == 0xa) {
            reacts = 1;
            break;
        }
        // fall through
    case 0xf:
        if (*code == 2 && (m_sub11d0.m_state3f0 == 9 || m_sub11d0.m_state3f0 == 0xb || m_sub11d0.m_state3f0 == 0xc)) {
            reacts = 1;
        }
        break;
    case 5:
    case 0x15:
        if (Func0CFFE0() || *code == 2) {
            reacts = 1;
        }
        break;
    case 0x11:
        if (Func0CFFE0()) {
            reacts = 1;
        } else if (*code == 2) {
            *code = 1;
        }
        break;
    case 0x12:
        if (Func0CFFE0()) {
            reacts = *code != 0xa;
        } else if (*code == 2) {
            *code = 1;
        }
        break;
    case 0x16:
        if ((entry->m_flags64 & 0x80000000) != 0 ||
            Hit::GetHitLayerCategory(record->m_attackerLayer38) != 1 || record->m_shot60 == nullptr ||
            record->m_shot60->m_level32 > m_sub6430.m_counter20c.m_level00) {
            return 0;
        }
        switch (record->m_skillSlot80) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (m_sub6430.m_counter20c.m_super04 == 0) {
                return 0;
            }
            break;
        case 4:
        case 5:
            if (m_sub6430.m_counter20c.m_ultimate08 == 0) {
                return 0;
            }
            break;
        case 7:
            break;
        default:
            return 0;
        }
        *out1 = 0;
        *out2 = 0.0f;
        *code = 0x20;
        break;
    case 0x17:
        if ((entry->m_flags64 & 0x80000000) != 0 ||
            Hit::GetHitLayerCategory(record->m_attackerLayer38) != 1 || record->m_shot60 == nullptr ||
            record->m_shot60->m_level32 > m_sub6430.m_value224) {
            return 0;
        }
        if (!m_sub6430.Reflects(record->m_skillSlot80)) {
            return 0;
        }
        *out1 = 0;
        *out2 = 0.0f;
        *code = 0x21;
        break;
    case 0x18:
        if ((entry->m_flags64 & 0x80000000) != 0 ||
            Hit::GetHitLayerCategory(record->m_attackerLayer38) != 1 || record->m_shot60 == nullptr ||
            record->m_shot60->m_level32 > m_sub6430.m_counter238.m_level00) {
            return 0;
        }
        switch (record->m_skillSlot80) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (m_sub6430.m_counter238.m_super04 == 0) {
                return 0;
            }
            break;
        case 4:
        case 5:
            if (m_sub6430.m_counter238.m_ultimate08 == 0) {
                return 0;
            }
            break;
        case 7:
            break;
        default:
            return 0;
        }
        *out1 = 0;
        *out2 = 0.0f;
        *code = 0x22;
        break;
    }
    // Retail clears the code twice here, so 0x20 to 0x22 never leave this function.
    if (reacts == 0) {
        if (*code != 0x20) {
            *code = 0;
        }
        *code = 0;
        *out4 = 0;
    }
    if (vf77(-1) == 1) {
        vf78(-1, 0);
    }
    return reacts == 0;
}

// [73] 0x1400d0f70
void Mob::vf73(MobHitList* list, MobHitResult* result) {
    if (IsInvincible()) {
        return;
    }
    if (!MobStateFunc120650(m_sub11d0.m_state3f0) && (m_flags58 & 0x2000000) != 0 &&
        !MobStateFunc120650(m_sub11d0.m_state3f0)) {
        return;
    }
    if ((m_flags5c & 0x1000) != 0) {
        return;
    }
    if (static_cast<unsigned int>(m_mode40 - 1) <= 1) {
        return;
    }
    int count = list->m_count18068;
    if (count > 0) {
        int layer = Func1473B0();
        int id = Func11F880(0);
        for (int i = 0; i < count; ++i) {
            MobHitRecord* record = &list->m_records[i];
            if (record->m_mob40 != this || record->m_id34 != layer) {
                continue;
            }
            result->m_value2b0 = record->m_valuec4;
            if (record->m_table70 == nullptr || MobFunc10BB20(this, record)) {
                continue;
            }
            if (record->m_mob40 != nullptr && MobFunc120BD0(record->m_mob40)) {
                continue;
            }
            if (record->m_other48 != nullptr && MobFunc120BD0(record->m_other48)) {
                continue;
            }
            if (record->m_other48 != nullptr &&
                (record->m_other48->m_sub11d0.m_state3f0 == 0x41 ||
                 MobFunc120520(record->m_other48))) {
                continue;
            }
            Mob* other = record->m_other48;
            if (other == nullptr || other->m_sub1fd0.GetTarget() != this ||
                (other->m_flags5c & 0x10) == 0) {
                continue;
            }
            int flag = (record->m_table70->m_entries[0].m_flags64 >> 27) & 1;
            int kind = MobIsKind1(record->m_kindd8);
            int index = vf74(record->m_pos10, 0, flag, kind);
            if (id != 0) {
                if ((m_flags58 & 0x10) != 0) {
                    index = 5;
                } else if (index != 3) {
                    index = 5;
                }
            }
            MobHitEntry* entry = &record->m_table70->m_entries[index];
            int code = entry->m_code00;
            if ((m_flags54 & 0x30) == 0 && vf62() && static_cast<unsigned int>(code) <= 3) {
                continue;
            }
            if ((record->m_flags90 & 0x10000) == 0 && !(0.0f >= m_time1ea0)) {
                if (m_code1e9c == code) {
                    continue;
                }
                m_code1e9c = -1;
                m_time1ea0 = 0.0f;
            }
            int out1;
            float out2;
            int out4;
            int out5;
            Func0DF7B0(entry, list, record, index, &out1, &out2, &code, &out4, &out5);
            int other_index = record->m_other48->m_index44;
            result->m_mob00 = this;
            result->m_others08[other_index] = record->m_other48;
            MobHitLink& link = result->m_links80[other_index];
            link.m_data = record->m_data78;
            link.m_record = record;
            link.m_entry = entry;
            link.m_entries = record->m_table70->m_entries;
            Func0E6AA0(entry, record->m_data78);
        }
    }
}

// [74] 0x1400c8bf0
int Mob::vf74(const void* pos, int frame, int arg3, int arg4) {
    if (vf77(-1) == 13) {
        return 5;
    }
    if (frame == 0) {
        if ((vf77(frame - 1) == 5 || vf77(frame - 1) == 0x15) && arg3 == 0) {
            return 5;
        }
    }
    switch (m_sub11d0.m_state3f0) {
    case 9:
    case 11:
    case 12:
    case 21:
        if (arg4 == 0) {
            MobRangeQuery query = {0x80};
            if (query.Check(this, pos)) {
                return 3;
            }
        }
        return 5;
    case 14:
        return 4;
    case 15:
        return 9;
    }
    if (MobIsAwokenState(this)) {
        MobRangeQuery query = {0x80};
        if (query.Check(this, pos)) {
            return 7;
        }
        return 1;
    }
    if (MobStateFunc120B90(m_sub11d0.m_state3f0)) {
        return 6;
    }
    int state = m_sub11d0.m_state3f0;
    if (MobIsState27To2D(state)) {
        return 6;
    }
    if (MobStateFunc120BB0(state)) {
        if (m_kind1d94 == 6 || m_kind1d94 == 0x15) {
            return 8;
        }
        return 2;
    }
    MobRangeQuery query = {0x80};
    if (query.Check(this, pos)) {
        return 3;
    }
    return 0;
}

// [50] 0x1400c7790: render the pending portraits (GUESS: purpose).
void Mob::vf50(Eva::EmDrawContext* context) {
    int was_drawn = m_portrait_drawn9d4;
    m_portrait_drawn9d4 = 0;
    int all_rendered = 1;
    Common::PortraitManager* manager = Common::PortraitManager::GetInstancePtr();
    if (manager != nullptr && manager->IsInitialized()) {
        for (int i = 0; i < 4; ++i) {
            unsigned int ids[3] = {m_portrait9a4[i], m_portrait9b4[i], m_portrait9c4[i]};
            for (unsigned int id : ids) {
                if (id != Common::PortraitManager::PORTRAIT_UNIT_HANDLE_INVALID &&
                    !manager->IsPortraitRendered(id)) {
                    all_rendered = 0;
                    if (manager->RenderPortrait(context, id)) {
                        m_portrait_drawn9d4 = 1;
                        manager->ClearPortraitRendering(id);
                    }
                }
            }
        }
        if (all_rendered != 1) {
            return;
        }
    }
    if (was_drawn == 1 && m_portrait_drawn9d4 == 0) {
        m_body4d8->Func146(0.0f, 1);
    }
}

// [43] 0x1400cfbd0: whether the body may be updated/drawn now (GUESS: purpose).
int Mob::vf43(int check_view) {
    MobBody* body = m_body4d8;
    if (body == nullptr) {
        return 0;
    }
    unsigned int flags = m_flags74;
    if ((flags & 0x1) != 0) {
        return 0;
    }
    if ((flags & 0x4) != 0) {
        return 0;
    }
    if ((flags & 0x10) != 0) {
        return 0;
    }
    if ((flags & 0x20) != 0) {
        return 0;
    }
    if ((flags & 0x80) != 0) {
        return 0;
    }
    if ((flags & 0x40) != 0) {
        return 0;
    }
    if ((flags & 0x800) != 0) {
        return 0;
    }
    if ((flags & 0x1000) != 0) {
        return 0;
    }
    if ((flags & 0x8) != 0) {
        return 0;
    }
    if ((m_flags68 & 0x1) != 0) {
        return 0;
    }
    if ((flags & 0x2000) != 0) {
        return 0;
    }
    MobModeGate* gate = g_mob_mode_gate;
    if (m_sub1fd0.m_value334 != 0) {
        if (!(gate->Func0B9160() >= 0.5f)) {
            return 0;
        }
    } else if (gate->Func0B9260(0) == 0 && gate->Func0B9230() == 1 &&
               gate->Func0B9160() > 0.5f) {
        return 0;
    }
    if (check_view != 0) {
        MobBattleObj4A80* obj = g_mob_battle_sys->m_obj4a80;
        if (GetSkillType() != 1 && (obj == nullptr || obj->Func182870() == 0)) {
            unsigned int screen = Common::GameRenderPass::GetInstancePtr()->GetDevidedScreenIndex();
            if (body->vf108(gate->Func0B90A0(screen), 1.0f, 1, 0)) {
                return 0;
            }
        }
    }
    MobModeGate* gate2 = g_mob_mode_gate;
    if (gate2 == nullptr) {
        return 0;
    }
    if (gate2->Func0B9400() == 0) {
        return 1;
    }
    Common::GameRenderPass* render_pass = Common::GameRenderPass::GetInstancePtr();
    if (render_pass == nullptr) {
        return 0;
    }
    Mob* mob = gate2->GetScreenMob(render_pass->GetDevidedScreenIndex());
    if (mob == nullptr) {
        return 0;
    }
    if (mob == this) {
        return 1;
    }
    Mob* target = mob->m_sub1fd0.GetTarget();
    if (target != this) {
        return 0;
    }
    MobSubB10* sub = &mob->m_sub_b10;
    if (sub == nullptr) {
        return 0;
    }
    Mob* other = sub->Func107470();
    if (other == nullptr) {
        return 0;
    }
    if (other->Func0C8770() != 0x1875) {
        return 0;
    }
    return 1;
}

// [24] 0x1400d6980: unlink a mutual partner pair (GUESS: purpose).
void Mob::vf24() {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return;
    }
    if (!m_stats0b0.HasPartner()) {
        return;
    }
    Mob* partner = m_stats0b0.GetPartner();
    if (partner == nullptr) {
        return;
    }
    if (!partner->m_stats0b0.HasPartner()) {
        return;
    }
    Mob* back = partner->m_stats0b0.GetPartner();
    if (back == nullptr) {
        return;
    }
    if (m_index44 != back->m_index44) {
        return;
    }
    sys->Unlink(back->m_index44, partner->m_index44);
    MobStatsB0 back_stats = back->m_stats0b0;
    MobStatsB0 partner_stats = partner->m_stats0b0;
    back_stats.m_partner300 = -1;
    partner_stats.m_partner300 = -1;
    back->m_stats0b0 = back_stats;
    partner->m_stats0b0 = partner_stats;
    back->m_body4d8->Func173(-1);
    partner->m_body4d8->Func173(-1);
}

// ---------------------------------------------------------------------------
// Queries and setters that the fighter states and the battle system share.

namespace {

// Angles are kept as multiples of 2 pi / 65536.
__forceinline float QuantizeAngle(float angle) {
    float scaled = angle * 10430.378f;
    float rounded = scaled >= 0.0f ? scaled + 0.5f : scaled - 0.499999940f;
    return static_cast<float>(static_cast<unsigned short>(
               static_cast<int>(static_cast<float>(static_cast<int>(rounded))))) *
           9.58738019e-05f;
}

inline float Smaller(float a, float b) { return a < b ? a : b; }
inline float Larger(float a, float b) { return a > b ? a : b; }

}  // namespace

// Controller of the fighter: 0 and 1 are run by this machine, 2 and 3 by another
// one. A quest's fighter that no other machine runs counts as local (0x1400c9340).
int Mob::GetControlKind() {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && sys->IsGbbMode() != 0) {
        MobQuestSys* quest = g_mob_quest_sys;
        if (quest != nullptr && m_controlKind50 == 3 && sys->Func155E40() != 0) {
            if (quest->m_flow908 == nullptr || quest->m_flow908->Func771DD0() == 0) {
                return 1;
            }
        }
    }
    return m_controlKind50;
}

// 0x1400d0210
int Mob::IsLocal() {
    return static_cast<unsigned int>(GetControlKind()) <= 1;
}

// 0x1400d0230: the fighter of the player at this machine.
int Mob::IsLocalPlayer() {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && IsPlayerIndex(sys->GetLocalPlayers(), m_index44)) {
        return 1;
    }
    return 0;
}

// 0x1400d02d0
int Mob::IsRemote() {
    return IsRemoteKind();
}

// 0x1400c96a0: the position, without the offset that the physics body adds.
Eva::EmVector Mob::GetPos() {
    return GetPosInline();
}

// 0x1400c8550: the position raised to the middle of the body.
Eva::EmVector Mob::GetCenterPos() {
    Eva::EmVector pos = GetPos();
    pos.y += m_stats0b0.m_centerHeight24c;
    return pos;
}

// 0x1400c95f0: the value of the quest cast that owns the fighter, or -1.
int Mob::GetQuestCastValue() {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && sys->IsGbbMode() == 1) {
        MobQuestSys* quest = g_mob_quest_sys;
        if (quest->m_casts960 != nullptr) {
            int id = m_sub1fd0.m_event_id330;
            if (id >= 0 && id < quest->m_casts960->GetCount()) {
                void* cast = quest->m_casts960->Get(id);
                if (cast != nullptr) {
                    typedef int(__fastcall * Fn)(void*);
                    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(cast))[0x2b8 / 8])(cast);
                }
            }
        }
    }
    return -1;
}

// 0x1400c3b30: on the ground and not on the way up.
int Mob::CheckGroundContact(int ignoreGroup) {
    if (IsTouchingGround() == 0) {
        return 0;
    }
    if (ignoreGroup == 0 && m_sub1fd0.m_kind31c == 0xb) {
        return 0;
    }
    if ((m_flags54 & 0x20) != 0) {
        return 0;
    }
    if ((m_flags54 & 0x1000) != 0 && m_velocity1a90.y > 0.0f) {
        return 0;
    }
    return 1;
}

// 0x1400c3b90
void Mob::Func0C3B90(int value) {
    for (int i = 0; i < 3; ++i) {
        m_arr28d0[i].Func10B1F0(value);
    }
}

// 0x1400da8c0
void Mob::Func0DA8C0(int value) {
    for (int i = 0; i < 3; ++i) {
        m_arr28d0[i].Func10B3C0(value);
    }
}

// 0x1400c8770: id of the awoken skill in use, or -1.
int Mob::Func0C8770() {
    const MobAwokenSkill* skill = m_sub11d0.FindAwokenSkill();
    if (skill == nullptr) {
        return -1;
    }
    return skill->m_id08;
}

// 0x1400d0370
int Mob::IsVfxState4Or5() {
    if (m_vfx9e0.m_obj20 != nullptr) {
        switch (m_vfx9e0.m_obj20->GetState()) {
        case 4:
        case 5:
            return 1;
        }
    }
    return 0;
}

// 0x1400d03b0
int Mob::IsVfxState6() {
    if (m_vfx9e0.m_obj20 != nullptr) {
        return m_vfx9e0.m_obj20->GetState() == 6;
    }
    return 0;
}

// 0x1400c8b40: height of the ground under the fighter.
float Mob::GetGroundHeight() {
    return GroundHeight();
}

// 0x1400d0030
int Mob::IsAboveGround(float height) {
    return GetPosInline().y - GroundHeight() >= height;
}

// 0x1400d00c0: in the air, but less than `height` above the ground.
int Mob::IsLowInAir(float height) {
    if ((m_flags54 & 0x30) != 0) {
        if (height < 0.0f) {
            height = g_mob_low_height;
        }
        return IsAboveGround(height) == 0;
    }
    return 0;
}

// 0x1400cffe0: the stamina break has time left.
int Mob::Func0CFFE0() {
    return IsGuarded();
}

// 0x1400d0020
int Mob::IsStaminaEmpty() {
    return m_stats0b0.m_hp0bc <= 0.0f;
}

// 0x1400d0ed0: the fighter stands on the ground from now on.
void Mob::SetGrounded() {
    if ((m_flags70 & 1) != 0) {
        return;
    }
    if (IsReplayed() || ((m_flags54 & 0x30) != 0 && m_sub1fd0.m_kind31c != 0xb)) {
        m_flags54 &= ~0x30u;
        PhysVarChar* body = m_owned4e0;
        if (body != nullptr && body->m_onGrounddc != 0) {
            if ((m_flags78 & 1) != 0) {
                m_pos1a70.y = GroundHeight();
            } else {
                body->SnapToGround();
            }
        }
    }
}

// 0x1400da800
void Mob::SetAirborne() {
    LeaveGround();
}

// 0x1400da850
void Mob::SetAirborneOrGrounded(int airborne) {
    if (airborne != 0) {
        LeaveGround();
    } else {
        SetGrounded();
    }
}

// 0x1400d8e90: turns the fighter, unless another machine decides where it looks.
void Mob::SetDir(const Eva::EmVector* dir, int apply) {
    if (g_mob_battle_sys->Func155E40() != 0 || !IsReplayed()) {
        ApplyDir(dir, apply);
    }
}

// 0x1400d8ef0
void Mob::SetYaw(float yaw, int apply) {
    if (g_mob_battle_sys->Func155E40() != 0 || !IsReplayed()) {
        ApplyYaw(yaw, apply);
    }
}

// 0x1400e7150: `apply` also ends the turn at once instead of blending to it.
void Mob::ApplyDir(const Eva::EmVector* dir, int apply) {
    Eva::EmVector flat = *dir;
    flat.y = 0.0f;
    if (flat.x * flat.x + flat.z * flat.z != 0.0f) {
        float yaw = QuantizeAngle(std::atan2(-flat.x, -flat.z));
        m_motion1cb0[0] = QuantizeAngle(m_motion1cb0[0]);
        m_motion1cb0[1] = MobNearestAngle(m_motion1cb0[0], yaw);
        Eva::EmVector& forward = Forward();
        forward = flat;
        float x = forward.x;
        float y = forward.y;
        float z = forward.z;
        float length = std::sqrt(y * y + x * x + z * z);
        if (length != 0.0f) {
            forward.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), forward.v);
        }
        if (apply != 0) {
            m_motion1cb0[0] = m_motion1cb0[1];
        }
        m_flags5c |= 4;
    }
}

// 0x1400e72e0
void Mob::ApplyYaw(float yaw, int apply) {
    float s = std::sin(yaw);
    float c = std::cos(yaw);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    Eva::EmMatrix m;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    Eva::EmVector dir;
    dir.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(g_mob_forward[0]), m.r[0]), _mm_mul_ps(_mm_set1_ps(g_mob_forward[1]), m.r[1])),
                                  _mm_mul_ps(_mm_set1_ps(g_mob_forward[2]), m.r[2])),
                       m.r[3]);
    ApplyDir(&dir, apply);
}

// 0x1400e7950
void Mob::SetPitch(float pitch, int apply) {
    m_motion1cb0[3] = QuantizeAngle(pitch);
    if (m_motion1cb0[3] <= 3.14159274f) {
        m_motion1cb0[3] = Smaller(m_motion1cb0[3], g_mob_pitch_max);
    } else {
        m_motion1cb0[3] = Larger(m_motion1cb0[3], g_mob_pitch_min);
    }
    m_motion1cb0[3] = MobNearestAngle(m_motion1cb0[2], m_motion1cb0[3]);
    if (apply != 0) {
        m_motion1cb0[2] = m_motion1cb0[3];
    }
}

// 0x1400d8f50: the stamina break. `seconds` <= 0 takes the fighter's own time.
void Mob::StartStaminaBreak(float seconds, int noAttacker) {
    if (m_sub1fd0.m_breakTime2f8 <= 0.0f && (m_flags54 & 0x8000000) == 0) {
        MobBattleObj4AB8* voices = MobGetBattleObj4AB8();
        if (voices != nullptr) {
            Mob* attacker = m_link1e20[0];
            int by;
            if (xv2p_ProtectIsGbbMode() != 0) {
                by = attacker != nullptr ? attacker->GetEventId() : -1;
            } else {
                by = attacker != nullptr ? attacker->m_index44 : -1;
            }
            voices->Func69B60(this, noAttacker != 0 ? -1 : by);
            if (static_cast<unsigned int>(GetControlKind()) <= 1 && g_mob_battle_sys != nullptr) {
                int isBoss = 0;
                switch (g_mob_battle_sys->GetPlayer(m_index44)->m_chara194) {
                case 0x329:
                case 0x334:
                case 0x341:
                case 0x345:
                    isBoss = 1;
                    break;
                }
                if (isBoss == 0 || noAttacker == 0) {
                    voices->Func653C0(this, 0x2e, -1, -1);
                }
            }
        }
    }
    if (seconds <= 0.0f) {
        seconds = m_stats0b0.m_factor2fc;
    }
    // Fighters with more stamina stay broken longer.
    float slope = 0.0f;
    const MobGlobalRates* rates = g_mob_rate_holder->Get();
    float span = rates->m_maxStamina24 - g_mob_base_stamina;
    if (span > 0.0f) {
        slope = (seconds * rates->m_breakRateec - seconds) / span;
    }
    seconds += (m_stats0b0.m_factor0c0 - g_mob_base_stamina) * slope;
    switch (vf77(-1)) {
    case 0x11:
    case 0x12: {
        MobBattleObj4AB8* voices = MobGetBattleObj4AB8();
        if (voices != nullptr) {
            float changed = seconds;
            voices->Func64C30(this, &changed);
            seconds = changed;
        }
        break;
    }
    }
    seconds *= 60.0f;
    m_sub1fd0.m_breakTotal2fc = seconds;
    m_sub1fd0.m_breakTime2f8 = seconds;
}

// ---------------------------------------------------------------------------
// Starting an action and changing the state.

// 0x1400e2c80: the actions a fighter stands or hovers in.
int IsIdleAction(int bacId, const Mob* mob) {
    switch (bacId) {
    case 0:
    case 1:
    case 0xbe:
    case 0xbf:
        return 1;
    }
    if (mob != nullptr) {
        static const int s_ntg = MobCharCodeToId("NTG");
        if (mob->m_stats0b0.m_model0c == s_ntg && (mob->m_flags58 & 3) != 0) {
            switch (bacId) {
            case 0x1f4:
            case 0x1f5:
                return 1;
            }
        }
    }
    return 0;
}

// 0x1400c6980
float SnapAngle(float angle) {
    return QuantizeAngle(angle);
}

// 0x1400d9ba0: turns by roll, then pitch, then yaw.
Eva::EmQuat* MultiplyQuat(Eva::EmQuat* a, const Eva::EmQuat* b);  // 0x140098350, in CameraBase

void SetRotationFromAngles(Eva::EmMatrix* out, float pitch, float yaw, float roll) {
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    out->Row(0) = identity.Row(0);
    out->Row(1) = identity.Row(1);
    out->Row(2) = identity.Row(2);
    out->Row(3) = identity.Row(3);
    float sp = std::sin(pitch);
    float cp = std::cos(pitch);
    float sy = std::sin(yaw);
    float cy = std::cos(yaw);
    float sr = std::sin(roll);
    float cr = std::cos(roll);
    out->m[0][0] = sy * sp * sr + cr * cy;
    out->m[0][1] = sr * cp;
    out->m[0][2] = sr * sp * cy - cr * sy;
    out->m[1][0] = cr * sp * sy - sr * cy;
    out->m[1][1] = cr * cp;
    out->m[1][2] = cy * sp * cr + sr * sy;
    out->m[2][0] = sy * cp;
    out->m[2][1] = -sp;
    out->m[2][2] = cy * cp;
}

// 0x1400c8890: the way the fighter faces, pitch and roll included.
Eva::EmVector Mob::GetDir() const {
    Eva::EmMatrix m;
    SetRotationFromAngles(&m, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
    const __m128 forward = g_mob_forwardv.v;
    Eva::EmVector dir;
    dir.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(forward, forward, 0x00), m.r[0]),
                                             _mm_mul_ps(_mm_shuffle_ps(forward, forward, 0x55), m.r[1])),
                                  _mm_mul_ps(_mm_shuffle_ps(forward, forward, 0xaa), m.r[2])),
                       m.r[3]);
    float x = dir.x;
    float y = dir.y;
    float z = dir.z;
    float length = std::sqrt(y * y + x * x + z * z);
    if (length != 0.0f) {
        dir.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), dir.v);
    }
    return dir;
}

// 0x1400c87a0: s_skill_types of the slot the current action belongs to, or -1.
int Mob::GetSkillType() const {
    const int bacId = m_sub11d0.m_bacId0b8;
    int slot = -1;
    int type = -1;
    if (bacId >= g_mob_skill_bac_bases[0]) {
        for (int i = 0; i < 9; ++i) {
            if (bacId < g_mob_skill_bac_bases[i]) {
                break;
            }
            slot = i;
        }
    }
    if (static_cast<unsigned int>(slot) <= 8) {
        type = s_skill_types[slot];
    }
    return type;
}

// "NTG" fighters stand in actions of their own while the low bits of
// m_flags58 are set (0x1400c92a0).
__forceinline int Mob::IsNtgInline() const {
    static const int s_ntg = MobCharCodeToId("NTG");
    if (m_stats0b0.m_model0c == s_ntg && (m_flags58 & 3) != 0) {
        return 1;
    }
    return 0;
}
int Mob::IsNtg() const {
    return IsNtgInline();
}

// 0x1400c8b00: flags of the ground the fighter touches.
unsigned __int64 Mob::Func0C8B00() {
    if (MobCheckAltCancel(this) != 0) {
        return 0x10;
    }
    if (m_owned4e0 != nullptr) {
        return m_owned4e0->m_groundFlagsb8;
    }
    return 0;
}

// 0x1400cff30: only for a fighter whose size file is the one that is loaded.
int Mob::GetFpfValue() {
    const FpfHeader* fpf = GetLoadedFpf(reinterpret_cast<const BattleCharacterFiles*>(m_files4d0));
    if (fpf != nullptr && m_body4d8 != nullptr) {
        if (MatchesFpf(fpf, m_stats0b0.m_character04, m_stats0b0.m_partSet08, m_body4d8->GetFpfVariant()) != 0) {
            return m_sub6430.m_value12c;
        }
    }
    return 0;
}

// 0x1400d9930: vf25 runs when a player's fighter goes to the computer or back.
void Mob::SetControlKind(int value) {
    if (m_controlKind50 == 0 || m_controlKind50 == 2) {
        if (value == 1 || value == 3) {
            vf25();
        }
    } else if (m_controlKind50 == 1 || m_controlKind50 == 3) {
        if (value == 0 || value == 2) {
            vf25();
        }
    }
    m_controlKind50 = value;
}

// 0x1400d9270
void Mob::SetKind22ec(int value) {
    if (value >= 0) {
        m_sub1fd0.m_kind31c = value;
    }
}

// 0x1400e73b0
void Mob::Teleport(const Eva::EmVector* pos) {
    m_vec1ab0 = Eva::EmMathConst::vZero;
    m_pos1a70 = *pos;
    m_pos1a70.w = 1.0f;
    m_previousPos1a80 = m_pos1a70;
    if (m_owned4e0 != nullptr) {
        m_owned4e0->SetPos(GetPos1a70());
    }
    if (m_body4d8 != nullptr) {
        m_body4d8->vf137();
    }
    if (m_bad_status.m_obj208 != nullptr) {
        MobShadowState* shadow = m_bad_status.m_obj208->GetState();
        if (shadow != nullptr) {
            shadow->m_moved254 = 1;
        }
    }
}

// 0x1400d9290: another machine's fighter is only moved when nothing it does
// decides its position, or by `force`.
void Mob::SetPos(const Eva::EmVector* pos, int force) {
    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
        if (m_sub1bf0.m_value04 <= 0 || m_value1bc0 <= 0.0f) {
            m_flags70 |= 0x100;
        }
    } else {
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys == nullptr || sys->GetKoCounter() == nullptr) {
            return;
        }
        if ((sys->GetFlags24() & 0x40) != 0 && sys->GetKoCounter()->Func0431E0() == -1 && sys->Func155E40() == 0 &&
            sys->m_value6f28 == 0 && sys->Func169CF0(m_index44) != 0 && MobFunc120BD0(this) == 0 &&
            m_sub11d0.m_state3f0 != 0x41 && sys->Func169CB0(m_index44) != 2 && vf65() == 0 && force == 0) {
            return;
        }
    }
    Teleport(pos);
}

// 0x1400c3be0
void Mob::PlayAction(int bacId) {
    if (bacId == -1) {
        return;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return;
    }
    // Some conditions have an idle action of their own.
    if ((m_flags68 & 4) != 0) {
        if (IsIdleAction(bacId, this) != 0) {
            bacId = (m_flags54 & 0x30) != 0 ? 0x47 : 0x44;
        }
    } else if (IsNtgInline() != 0) {
        if (IsIdleAction(bacId, this) != 0) {
            bacId = ((m_flags54 & 0x30) != 0 ? 1 : 0) + 0x1f4;
        }
    } else if ((m_stats0b0.m_flags00 & 0x10) != 0) {
        if (IsIdleAction(bacId, this) != 0) {
            unsigned int inAir = m_flags54 & 0x30;
            int idle = inAir != 0 ? m_stats0b0.m_idleActionAir34 : m_stats0b0.m_idleAction30;
            int normal = inAir != 0;
            int current = m_sub11d0.m_bacId0b8;
            if (m_sub1fd0.m_kind31c == 0xd) {
                if (current == m_stats0b0.m_idleActionAir34 || current == m_stats0b0.m_idleAction30 || GetSkillType() == 5) {
                    idle = bacId;
                }
            } else if (idle == normal) {
                idle = bacId;
            }
            bacId = idle;
        }
    }
    m_body4d8->vf83(1.0f);
    m_value1b7c = 0;
    if (IsIdleAction(bacId, this) != 0) {
        m_value1b80 = -1;
    }
    if ((m_flags58 & 0x800) != 0) {
        m_flags58 &= ~0x800u;
        if (m_owned4e0 != nullptr) {
            m_owned4e0->SetRadius(m_phys_value641c);
        }
    }
    if ((m_flags54 & 0x30) == 0) {
        SetPitch(0.0f, 0);
        m_motion1cb0[4] = 0.0f;
        m_motion1cb0[5] = 0.0f;
    }
    m_value1ce0 = m_sub11d0.m_states3f8[m_sub11d0.m_state3f0]->GetElapsedTime();
    if ((m_flags78 & 0x10000) != 0) {
        m_motion1cb0[6] = 0.0f;
    } else {
        m_motion1cb0[6] = m_sub11d0.m_states3f8[m_sub11d0.m_state3f0]->vf06();
    }
    m_value1ce4 = 0;
    m_value1ce8 = 0;
    vf78(-1, 0);
    m_obj9d8->Func17440();
    m_obj9d8->Func17480();
    m_vfx9e0.m_obj10->Reset();
    m_vfx9e0.m_obj18->Reset();
    m_sub_a10.Reset();
    m_sub_b10.Reset();
    unsigned int oldFlags = m_flags54;
    m_flags54 &= 0x0a00acdf;
    m_flags58 &= 0x7efffbff;
    m_flags74 &= ~1u;
    m_flags70 &= 0xfffebfff;
    m_flags5c &= 0xffd99fff;
    m_flags60 &= 0xffe6bf54;
    if ((oldFlags & 0x20) != 0) {
        SetAirborne();
    }
    if (m_sub1fd0.m_restore32c != 0) {
        m_sub1fd0.m_partSet328 = -1;
        m_sub1fd0.m_restore32c = 0;
        int index = m_stats0b0.m_partSet08;
        const MobBcsHeader* bcs = m_files4d0->m_bcs00->m_header08;
        const void* partSet = nullptr;
        if (bcs != nullptr) {
            if (index < bcs->m_count0c && bcs->m_offsets18 != 0 && static_cast<unsigned int>(index) < bcs->m_count0c) {
                unsigned int offset = reinterpret_cast<const unsigned int*>(reinterpret_cast<const unsigned char*>(bcs) + bcs->m_offsets18)[static_cast<unsigned int>(index)];
                if (offset != 0) {
                    partSet = reinterpret_cast<const unsigned char*>(bcs) + offset;
                }
            }
        }
        if (partSet != nullptr) {
            m_body4d8->SetPartSet(index);
            m_body4d8->vf01(0.0f, 0);
            if (index != m_stats0b0.m_partSet08) {
                m_sub1fd0.m_partSet328 = index;
                m_sub1fd0.m_restore32c = 0;
            }
        }
    }
    if (m_sub11d0.m_state3f0 != 0x35) {
        sys->Func156D30(this);
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44)) {
        sys->SetFlag2000Off(1);
        Common::Scene::GetInstancePtr()->EnableNotDrawFog(0);
    }
    if (sys->m_obj4a80 == nullptr || sys->m_obj4a80->m_flag6e8 == 0) {
        m_body4d8->vf21(10, 0, 0.0f, 0);
    }
    m_body4d8->vf21(11, 0, 0.0f, 0);
    m_body4d8->vf21(9, 0, 0.0f, 0);
    m_body4d8->vf49(0);
    m_vec1ae0 = Eva::EmMathConst::vZero;
    m_vec1af0 = Eva::EmMathConst::vZero;
    if (sys->Func155E40() == 0) {
        reinterpret_cast<Command*>(m_state4e8)->PadThunk1FBF80();
    }
    m_sub1fd0.m_id30c = -1;
    m_sub2328.m_value2c = 0;
    m_value63e0 = -1;
    m_value63e4 = -1;
    m_value63e8 = 0;
    if (m_sub63f0.IsActive() == 0 || (m_sub63f0.m_flags28 & 1) == 0) {
        m_sub63f0.Reset();
    }
    m_sub1bf0.Reset();
    if (m_bad_status.m_obj208 != nullptr) {
        MobShadowState* shadow = m_bad_status.m_obj208->GetState();
        if (shadow != nullptr) {
            shadow->m_value10 = 0;
        }
    }
    m_sub1d40.Clear();

    MobAction* action = reinterpret_cast<MobAction*>(&m_sub11d0);
    action->StartAction(bacId);
    if (g_mob_battle_sys->Func156120(nullptr) == 0 && m_sub11d0.m_state3f0 != 0 && m_sub11d0.m_state3f0 != 0x33 &&
        m_sub11d0.m_state3f0 != 0x34 && (m_stats0b0.m_flags00 & 0x10) != 0) {
        m_sub11d0.m_rate0f8 = m_stats0b0.m_actionRate38;
    } else {
        m_sub11d0.m_rate0f8 = 1.0f;
    }
    int turned = TurnToRoot(m_flags5c >> 31);
    m_flags5c &= 0x7fffffff;
    if (m_sub11d0.m_entry0c0 != nullptr && (*m_sub11d0.m_entry0c0 & 0x40) != 0) {
        m_flags60 |= 0x20000;
    }
    if (m_mode40 != 1 && m_sub1fd0.m_kind31c != 0xc && m_mode40 != 2 && m_sub11d0.m_previousState3f4 != 8) {
        m_motion1cb0[1] = SnapAngle(m_motion1cb0[1]);
        m_motion1cb0[0] = m_motion1cb0[1];
    } else {
        SetYaw(m_motion1cb0[0], 1);
    }
    switch (m_sub11d0.m_state3f0) {
    case 4:
    case 0x33:
    case 0x34:
        m_motion1cb0[3] = QuantizeAngle(m_motion1cb0[3]);
        m_motion1cb0[2] = m_motion1cb0[3];
        break;
    }
    m_vec1ab0 = Eva::EmMathConst::vZero;
    // The entries that start on the first frame act at once.
    action->vf04();
    if (turned != 0) {
        MobBodyAnim* anim = m_body4d8->vf104(-1);
        if (anim != nullptr && (anim->m_flags48 & 0x4000) == 0) {
            anim->m_value7c = 1.0f;
        }
    }
    action->vf08();
    action->vf11();
    action->vf12();
    action->vf22();
    action->vf25();
    action->vf26();
    action->vf23();
    action->vf27();
    action->vf34();
    action->vf35();
    m_sub11d0.m_value0d0 = -1;
    int state = m_sub11d0.m_state3f0;
    if (((state - 5) & ~3) == 0 && state != 7) {
        action->PreviewMovementAtOffset(m_startFrame84);
    }
    m_flags60 &= ~0x40u;
}

__forceinline void Mob::ResetPitchTarget() {
    m_motion1cb0[3] = 0.0f;
    m_motion1cb0[3] = Smaller(g_mob_pitch_max, m_motion1cb0[3]);
    m_motion1cb0[3] = MobNearestAngle(m_motion1cb0[2], m_motion1cb0[3]);
}

// 0x1400c4570
void Mob::ChangeState(int state) {
    if (state < 0) {
        return;
    }
    m_flags5c &= ~0x80u;
    if (state == 0x34 || state == 0x41) {
        m_value1ea8 = -1.0f;
        m_value1eac = -1.0f;
        m_value1eb0 = -1.0f;
        if (state == 0x34) {
            if (GetCommand()->m_bufferedResultEA0.GetSkillSlot() == 6) {
                GetCommand()->ResetBcmState();
            }
        }
    } else {
        if ((m_flags54 & 4) != 0 || DelayState(state) != 0) {
            return;
        }
        if (m_value1f30 != 0 && MobStateFunc120650(state) != 0 && (m_hitFlags1df8 & 0x1000000) == 0 && vf77(-1) != -1 &&
            GetCommand()->m_bufferedResultEA0.GetSkillSlot() == 6) {
            if ((m_flags54 & 0x2000) != 0) {
                m_flags54 &= ~0x2000u;
                m_value1ea8 = -1.0f;
            }
            return;
        }
    }
    m_value2738 = 0;
    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
        ++m_unk2730;
    }
    if (m_forcedState287c < 0) {
        SetupState(state, reinterpret_cast<const unsigned char*>(&GetCommand()->m_bufferedResultEA0.m_resolvedEntry20)[0x6b] & 1);
    }
    m_obj9d8->Func17710();
    if (state != 0x12) {
        m_obj9d8->Func176C0();
    }
    g_shotManager14157f960->SetAlphaAll(this, 0.0f);
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && sys->GetKoCounter() != nullptr) {
        m_rand0a0.SetSeed(m_index44 + m_unk2730);
    }
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && state == 0x12) {
        // A skill that is no combination gives some ki.
        const BcmEntry* command = &GetCommand()->m_bufferedResultEA0.m_resolvedEntry20;
        int gains;
        if (command == nullptr) {
            gains = 1;
        } else {
            gains = command->m_receiverType4c != 2;
            if (command->m_receiverType4c == 3 || command->m_receiverType4c == 4 || command->m_receiverType4c == 11) {
                goto noGain;
            }
        }
        if (m_sub1fd0.m_id30c >= 0) {
        noGain:
            gains = 0;
        }
        if (command->m_kiCost40 > 0 || command->m_cost44 > 0.0f) {
            gains = 0;
        }
        if (static_cast<unsigned int>(GetSkillType()) > 1 && gains != 0) {
            float amount = m_stats0b0.GetKiGain();
            if (m_sub1fd0.m_kind31c == 0xa) {
                amount = m_stats0b0.m_factor074;
            }
            AddKi(amount, 1);
        }
        const Command* cmd = GetCommand();
        for (__int64 i = 0; i < 9; ++i) {
            if (cmd->m_bufferedResultEA0.m_bcmFile08 == cmd->m_skillBcmD58[i]) {
                break;
            }
        }
    }
    if ((m_flags60 & 0x80000) != 0) {
        m_flags54 &= ~0x30u;
        LeaveGround();
    } else if (IsTouchingGround() != 0 && MobCheckAltCancel(this) == 0 && (Func0C8B00() & 0x10) == 0) {
        SetGrounded();
    } else {
        LeaveGround();
    }
    m_flags60 &= ~0x80000u;

    m_sub11d0.m_states3f8[m_sub11d0.m_state3f0]->OnExit();
    m_sub11d0.m_previousState3f4 = m_sub11d0.m_state3f0;
    m_sub11d0.m_state3f0 = state;
    if (state != 0x12 && state != 0x33) {
        m_value668c = -1;
    }
    if (state == 0x34) {
        g_mob_vfx_system->Func963CF0(&m_vfx9e0);
        g_shotManager14157f960->CancelByOwner(this);
    }
    m_sub11d0.m_states3f8[m_sub11d0.m_state3f0]->OnEnter();

    // The push of the hit that caused the state.
    m_flags5c &= ~0x200000u;
    if (MobStateFunc1208D0(state) != 0 && 0.0f != m_hitSpeed1dbc) {
        m_flags5c &= ~0x200000u;
        if ((m_hitFlags1df8 & 0x4000) != 0) {
            int inAir = (m_flags54 & 0x30) != 0;
            float x = m_hitTarget1dd0[0];
            float y = m_hitTarget1dd0[1];
            float z = m_hitTarget1dd0[2];
            if (inAir == 0) {
                y = GetPos1a70().y;
            }
            Eva::EmVector target;
            target.x = x;
            target.y = y;
            target.z = z;
            target.w = 1.0f;
            StartPull(inAir, target, m_hitSpeed1dbc, m_hitDecay1dc0, static_cast<float>(m_hitTime1de2));
            ApplyPull(0.0f);
            m_flags5c |= 0x200000;
        } else {
            float decay = m_hitDecay1dc0;
            if ((m_hitFlags1df8 & 0x200000) != 0) {
                m_hitTarget1dd0[0] = 0.0f;
                m_hitTarget1dd0[1] = 0.0f;
                m_hitTarget1dd0[2] = m_hitSpeed1dbc;
                SetVelocity(&Eva::EmMathConst::vZero, decay);
                Func121160();
            } else {
                Eva::EmVector push;
                push.v = _mm_mul_ps(_mm_loadu_ps(&m_hitDir1d70.x), _mm_set1_ps(m_hitSpeed1dbc));
                Eva::EmVector velocity;
                velocity.x = push.x;
                velocity.y = 0.0f;
                velocity.z = push.z;
                velocity.w = push.w;
                SetVelocity(&velocity, decay);
            }
        }
    }
    m_flags60 &= ~0x40000u;
    MobModeGate* gate = g_mob_mode_gate;
    if (gate != nullptr) {
        if (MobStateFunc121000(m_sub11d0.m_previousState3f4) == 0 || MobStateFunc121000(m_sub11d0.m_state3f0) == 0) {
            gate->Func0B8CB0(m_index44);
        }
    }
}

// ---------------------------------------------------------------------------
// Ki, health and what the states ask about the fighter.

namespace {
inline float ClampGauge(float value, float maximum) {
    return value < 0.0f ? 0.0f : Smaller(maximum, value);
}
}  // namespace

// 0x1400c0c90: `notify` tells the effects when the gauge becomes full.
void Mob::AddKi(float amount, int notify) {
    if (amount < 0.0f || (m_flags78 & 0x20000) != 0) {
        return;
    }
    if (IsRemoteKind() && MobFunc120BD0(this) == 0) {
        return;
    }
    float before = m_stats0b0.m_ki05c;
    float maximum = m_stats0b0.m_maxKi060;
    float ki = ClampGauge(before + amount, maximum);
    m_stats0b0.m_ki05c = ki;
    if (ki >= maximum && ki > before && maximum > before && notify != 0) {
        m_vfx9e0.m_obj20->Func1026D0();
    }
}

// 0x1400c0e00
void Mob::Heal(float amount) {
    if (vf62() != 0 || amount < 0.0f) {
        return;
    }
    float maximum = m_stats0b0.m_factor054;
    float health = ClampGauge(amount + m_stats0b0.m_value50, maximum);
    m_stats0b0.m_value50 = health;
    if (health + m_stats0b0.m_recoverable058 > maximum) {
        m_stats0b0.m_recoverable058 = maximum - health;
    }
}

// 0x1400c7500: health lost without a hit. The quest may keep a percentage.
void Mob::DrainHealth(float amount, float recoverRate, int clearRecoverable) {
    if (IsRemoteKind()) {
        return;
    }
    amount = Larger(amount, 0.0f);
    m_stats0b0.m_value50 -= amount;
    if (clearRecoverable != 0) {
        m_stats0b0.m_recoverable058 = 0.0f;
    }
    if (m_stats0b0.m_value50 < 0.0f) {
        m_stats0b0.m_value50 = 0.0f;
        m_stats0b0.m_recoverable058 = 0.0f;
    } else {
        m_stats0b0.m_recoverable058 += amount * recoverRate;
    }
    float keepPercent = m_sub1d04.m_value18;
    if (keepPercent > 0.0f) {
        float least = m_stats0b0.m_factor054 * 0.01f * keepPercent;
        if (m_stats0b0.m_value50 <= least) {
            m_stats0b0.m_value50 = least;
            m_stats0b0.m_recoverable058 = 0.0f;
        }
    }
}

// 0x1400cea50: the push decays by `decay`.
void Mob::SetVelocity(const Eva::EmVector* velocity, float decay) {
    ResetPitchTarget();
    m_push1ec0 = *velocity;
    m_pushDecay1ed0 = decay;
    m_velocity1a90 = *velocity;
    m_flags54 |= 0x4000;
}

// 0x1400d70a0
void Mob::SetActionRate(float rate) {
    if (g_mob_battle_sys->Func156120(nullptr) == 0) {
        switch (m_sub11d0.m_state3f0) {
        case 0:
        case 0x33:
        case 0x34:
            break;
        default:
            if ((m_stats0b0.m_flags00 & 0x10) != 0) {
                rate *= m_stats0b0.m_actionRate38;
            }
            break;
        }
    }
    m_sub11d0.m_rate0f8 = rate;
}

// 0x1400e2d50: nothing can hit the fighter now.
int Mob::IsInvincible() {
    if ((m_flags78 & 0x100) != 0) {
        return 1;
    }
    if ((m_flags58 & 0x400) == 0) {
        if (vf77(-1) == 0) {
            return 1;
        }
        if ((m_flags70 & 0x20000) == 0 || MobStateFunc120650(m_sub11d0.m_state3f0) == 0) {
            if (HasInvincibleTime()) {
                return 1;
            }
        }
    }
    if (m_sub11d0.m_state3f0 == 0x35) {
        return 1;
    }
    if (MobFunc120BD0(this) != 0 && m_value2738 == 0) {
        return 1;
    }
    if (m_sub11d0.m_state3f0 == 0x39 || (m_flags64 & 0x40) != 0 || (m_flags68 & 1) != 0) {
        return 1;
    }
    if ((m_mode40 == 1 || m_mode40 == 2) && vf62() != 0) {
        return 1;
    }
    return 0;
}

// 0x1400e2980: some fighters play action 0xcc before a charge (state 2) or a
// skill (0x12, 0x50). The new state then waits in m_forcedState287c.
int Mob::DelayState(int state) {
    if (IsRemoteKind()) {
        return 0;
    }
    if (m_mode40 == 1 || m_mode40 == 2 || (m_flags5c & 4) != 0 || m_sub1fd0.m_kind31c == 0xb) {
        return 0;
    }
    if (g_mob_battle_sys != nullptr) {
        MobBattleObj4A80* obj = g_mob_battle_sys->m_obj4a80;
        if (obj != nullptr && obj->m_kind34 == 1 && obj->Func182870() == 0) {
            return 0;
        }
    }
    if (m_value2878 != 0) {
        if (state == 2) {
            if (m_sub11d0.m_state3f0 != 0x12 && GetCommand() != nullptr &&
                (GetCommand()->m_ring20[GetCommand()->m_ringHeadC20].m_dirFlags04 & 2) != 0 && m_forcedState287c < 0 &&
                m_value2880 == 0) {
                m_forcedState287c = state;
                m_value2880 = 1;
                PlayAction(0xcc);
                return 1;
            }
        } else if (state == 0x12 || state == 0x50) {
            const Command* command = GetCommand();
            if (command != nullptr) {
                const BcmEntry* entry = &command->m_bufferedResultEA0.m_resolvedEntry20;
                if (entry != nullptr && entry->m_value2e == 2) {
                    return 0;
                }
            }
            int current = m_sub11d0.m_state3f0;
            if (current == 2 || current == 0xd || (current == 9 && state == 0x50)) {
                if (state == 0x12 && command != nullptr) {
                    const CommandInputFrame& frame = command->m_ring20[command->m_ringHeadC20];
                    if (frame.m_buttons00 > 0 && (frame.m_dirFlags04 & 2) != 0) {
                        return 0;
                    }
                }
                if (m_forcedState287c < 0 && m_value2880 == 0) {
                    m_forcedState287c = state;
                    m_value2880 = 1;
                    PlayAction(0xcc);
                }
                return 1;
            }
        }
    }
    m_value2884 = 0;
    return 0;
}

// 0x1400d6f70: undoes Func0D7030.
void Mob::Func0D6F70() {
    if (IsRemoteKind() && m_value273c == 1) {
        return;
    }
    if ((m_flags68 & 1) == 0) {
        m_flags78 &= ~0x8020u;
    }
    MobModeGate* gate = g_mob_mode_gate;
    if (gate->Func0B9260(0) == 1) {
        int mask = 0x70000;
        gate->Func0B8C70(0, &mask);
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44)) {
        m_flags74 &= ~1u;
        if ((m_flags68 & 1) != 0) {
            MobFunc105290(this);
        }
        if (m_sub1fd0.m_value334 != 0) {
            m_vfx9e0.m_obj20->Func102810();
        }
    }
    m_sub1fd0.m_value334 = 0;
}

// 0x1400d7030
void Mob::Func0D7030() {
    if (IsRemoteKind() && m_value273c == 1) {
        return;
    }
    m_flags78 |= 0x8020;
    MobModeGate* gate = g_mob_mode_gate;
    if (gate != nullptr) {
        int mask = 0x70000;
        gate->Func0B8C70(1, &mask);
        gate->Func0B8D40();
    }
    m_sub1fd0.m_value334 = 1;
}

// 0x1400d18c0: from the fighter's axes to the world's.
void Mob::RotateToWorld(Eva::EmVector* v) const {
    Eva::EmMatrix m;
    SetRotationFromAngles(&m, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
    v->v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v->x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v->y), m.r[1])),
                                 _mm_mul_ps(_mm_set1_ps(v->z), m.r[2])),
                      m.r[3]);
}

// 0x1400df180: takes the fighter's yaw out of a world direction.
void Mob::RemoveYaw(Eva::EmVector* v) const {
    float angle = -m_motion1cb0[0];
    float s = std::sin(angle);
    float c = std::cos(angle);
    Eva::EmMatrix m = Eva::EmMathConst::mIdentity;
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    v->v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v->x), m.r[0]), _mm_mul_ps(_mm_set1_ps(v->y), m.r[1])),
                                 _mm_mul_ps(_mm_set1_ps(v->z), m.r[2])),
                      m.r[3]);
}

// 0x1400c8950
Eva::EmVector Mob::GetUp() const {
    Eva::EmMatrix m;
    SetRotationFromAngles(&m, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
    const __m128 up = g_mob_upv.v;
    Eva::EmVector dir;
    dir.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(up, up, 0x00), m.r[0]),
                                             _mm_mul_ps(_mm_shuffle_ps(up, up, 0x55), m.r[1])),
                                  _mm_mul_ps(_mm_shuffle_ps(up, up, 0xaa), m.r[2])),
                       m.r[3]);
    float x = dir.x;
    float y = dir.y;
    float z = dir.z;
    float length = std::sqrt(y * y + x * x + z * z);
    if (length != 0.0f) {
        dir.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), dir.v);
    }
    return dir;
}

// 0x1400e56a0: place and movement as for a new fighter.
void Mob::ResetMovement() {
    m_pos1a70 = Eva::EmMathConst::vW;
    m_previousPos1a80 = Eva::EmMathConst::vW;
    m_velocity1a90 = Eva::EmMathConst::vZero;
    m_vec1aa0 = Eva::EmMathConst::vZero;
    m_vec1ab0 = Eva::EmMathConst::vZero;
    m_vec1ac0 = Eva::EmMathConst::vZero;
    m_vec1ad0 = Eva::EmMathConst::vZero;
    m_vec1ae0 = Eva::EmMathConst::vZero;
    m_vec1af0 = Eva::EmMathConst::vZero;
    m_vec1b00 = Eva::EmMathConst::vUp;
    m_bodyOffset1b10 = Eva::EmMathConst::vZero;
    m_vec1b20 = Eva::EmMathConst::vZero;
    m_contacts1b30[0] = 0;
    m_contacts1b30[1] = 0;
    m_contacts1b30[2] = 0;
    m_contacts1b30[3] = 0;
    m_contacts1b30[4] = 0;
    m_contacts1b30[5] = 0;
    m_contacts1b30[6] = 0;
    m_contacts1b30[7] = 0;
    m_value1b50 = 0;
    m_vec1b60 = Eva::EmMathConst::vZero;
    m_ascending1b70 = 0;
    m_descending1b74 = 0;
    m_descendingByBoth1b78 = 0;
    m_value1b7c = 0;
    m_value1b80 = -1;
    m_sub1bf0.Reset();
    m_value1b90 = 0;
    m_vec1ba0 = Eva::EmMathConst::vW;
    m_vec1bb0 = Eva::EmMathConst::vW;
    m_value1bc0 = 0.0f;
    m_value1bc4 = 0;
    m_vec1bd0 = Eva::EmMathConst::vW;
    m_value1be0 = 0;
}

// 0x1400c4340: another action in place of the current one, at the same time.
void Mob::ReplaceAction(int bacId) {
    if (bacId == -1) {
        return;
    }
    int time = m_sub11d0.m_value0d0;
    m_vfx9e0.m_obj10->Reset();
    m_vfx9e0.m_obj18->Reset();
    MobAction* action = reinterpret_cast<MobAction*>(&m_sub11d0);
    action->StartActionThunk(bacId);
    m_sub11d0.m_rate0f8 = g_mob_battle_sys->Func156120(nullptr) == 0 && m_sub11d0.m_state3f0 != 0 && m_sub11d0.m_state3f0 != 0x33 &&
                                  m_sub11d0.m_state3f0 != 0x34 && (m_stats0b0.m_flags00 & 0x10) != 0
                              ? m_stats0b0.m_actionRate38
                              : 1.0f;
    TurnToRoot(0);
    m_sub11d0.m_flags360 |= 0x20;
    m_sub11d0.m_value0d0 = time;
    reinterpret_cast<MobAction&>(m_sub11d0).vf04();
    m_sub11d0.m_flags360 &= ~0x20u;
    reinterpret_cast<MobAction&>(m_sub11d0).vf12();
    int frame = action->ComputeLocalAnimFrame(time);
    MobBodyAnim* anim = m_body4d8->vf104(-1);
    if (anim != nullptr) {
        MobBodyAnimSetFrame(anim, static_cast<float>(static_cast<unsigned short>(frame)) * (1.0f / 65536.0f) +
                                      static_cast<float>(frame >> 16));
        m_body4d8->vf01(0.0f, 0);
    }
    action->AdvanceFrame(0.0f);
    if (m_sub11d0.m_previousFrame0cc != -1) {
        --m_sub11d0.m_previousFrame0cc;
    }
    m_flags70 |= 0x4000;
}

// 0x1400e0900
int Mob::IsTouchingGround() {
    if (m_value1cec == 0) {
        float ground = m_owned4e0 != nullptr ? m_owned4e0->m_groundHeightb0 : 0.0f;
        Eva::EmVector pos = m_pos1a70;
        if (MobCheckAltCancel(this) != 0) {
            ground = -1.0f;
        }
        if (pos.y - ground > 0.2f) {
            return 0;
        }
    }
    return 1;
}

// 0x1400d55d0
void Mob::ClearSkillOverride() {
    m_sub6430.m_value168 = 0;
    m_sub6430.m_overridden16c = 0;
    std::memset(m_sub6430.m_override170, 0, 0x70);
    m_sub6430.m_overrideSlot1e0 = -1;
    m_sub6430.m_value1e4 = -1;
    m_sub6430.m_value1e8 = 0;
    m_sub6430.m_value1ec = -1;
    m_sub6430.m_value1f0 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Battle {

// 0x1400e5510: forgets the last hit, the combo, the push and the pull.
void Mob::ResetDamageState() {
    m_vec1d60 = Eva::EmMathConst::vZero;
    m_hitDir1d70 = Eva::EmMathConst::vZero;
    m_vec1d80 = Eva::EmMathConst::vZero;
    m_value2720 = 0;
    std::memset(&m_kind1d94, 0, 0x80);
    m_value1e18 = 0;
    m_link1e20[0] = nullptr;
    m_link1e20[1] = nullptr;
    m_link1e20[2] = nullptr;
    m_value1e38 = 0;
    m_value1e40 = 0;
    m_value1e48 = 0;
    m_lastDamage1e4c = 0.0f;
    m_comboDamage1e50 = 0.0f;
    m_comboCount1e8c = 0;
    m_comboMob1e90 = nullptr;
    m_invincibleTime1e98 = 0.0f;
    m_code1e9c = -1;
    m_time1ea0 = 0.0f;
    vf78(-1, 0);
    m_value1ea8 = -1.0f;
    m_value1eac = -1.0f;
    m_value1eb0 = -1.0f;
    m_push1ec0 = Eva::EmMathConst::vZero;
    m_pushDecay1ed0 = 0.0f;
    m_pullInAir1ed4 = 0;
    reinterpret_cast<Eva::EmVector&>(m_pullTarget1ee0) = Eva::EmMathConst::vZero;
    m_pullSpeed1ef0 = 0.0f;
    m_pullDecay1ef4 = 0.0f;
    m_pullTime1ef8 = 0.0f;
    reinterpret_cast<Eva::EmVector&>(m_vec1f00) = Eva::EmMathConst::vZero;
    m_value1f10 = -1;
    m_value1f14 = -1;
    m_value1f18 = -1;
    m_vec1f20 = Eva::EmMathConst::vW;
    m_value2720 = 0;
    m_value1f34 = 0;
    m_value1f44 = 0;
}

// 0x1400e2e10: 1 when this hit has no effect on the fighter.
int Mob::IgnoresHit(const MobHitSource* source) {
    MobBattleSys* system = g_mob_battle_sys;
    if (system == nullptr || system->Func156120(nullptr) != 0) {
        return 1;
    }
    if (system->IsGbbMode() && source != nullptr &&
        source->m_team31 != m_sub1fd0.m_event_id330) {
        return 1;
    }
    if (source != nullptr) {
        unsigned char kind = source->m_kind19;
        if (kind >= 0x33 && (kind <= 0x34 || kind == 0x41 || static_cast<unsigned char>(kind - 0x48) <= 5)) {
            return 1;
        }
    }
    if (m_sub11d0.m_state3f0 == 0x41) {
        return 1;
    }
    if (MobFunc120BD0(this) != 0) {
        float time = m_invincibleTime1e98;
        m_invincibleTime1e98 = 0.0f;
        int invincible = IsInvincible();
        m_invincibleTime1e98 = time;
        if (invincible != 0) {
            return 1;
        }
    }
    if (MobFunc120520(this) != 0) {
        if (MobFunc1205B0(this) == 0 || m_sub_b10.Func108610() == 0) {
            return 1;
        }
    }
    return 0;
}

// 0x1400cf600: 1 while the fighter counts as in the air for this action.
int Mob::IsAirborne(const MobActionRef* action) {
    if ((m_flags78 & 0x1000) == 0) {
    unsigned __int64 ground;
    if (MobCheckAltCancel(this) != 0) {
        ground = 0x10;
    } else if (m_owned4e0 != nullptr) {
        ground = m_owned4e0->m_groundFlagsb8;
    } else {
        ground = 0;
    }
    if ((ground & 0x10) != 0) {
        return 1;
    }
    if ((m_flags54 & 0x30) != 0) {
        float height = g_mob_low_height * 0.5f;
        if (height < 0.0f) {
            height = g_mob_low_height;
        }
        if (IsAboveGround(height) != 0) {
            return 1;
        }
    }
    if ((m_mode40 == 0 || m_mode40 == 3) && action != nullptr &&
        static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1) {
        Mob* target = m_sub1fd0.m_target050;
        if (target != nullptr && (target->m_flags54 & 0x30) != 0 &&
            target->IsAboveGround(g_mob_low_height) != 0 &&
            MobStateFunc120BB0(m_sub1fd0.GetTarget()->m_sub11d0.m_state3f0) == 0 &&
            reinterpret_cast<MobAction&>(m_sub11d0).HasType0EFlag2(action->m_bacId20) == 0) {
            return 1;
        }
    }
        if (IsAboveGround(0.5f) != 0) {
            return 1;
        }
    }
    return 0;
}

// 0x1400d30d0: plays an effect at the middle of the fighter's body.
void Mob::PlayEffect(int arg, int effectId, int attach) {
    MobVfxSystem* vfx = g_mob_vfx_system;
    MobVfxParam param;
    Eva::EmVector pos;
    if (m_owned4e0 != nullptr && !IsPhysicsOff()) {
        Eva::EmVector ground = m_owned4e0->GetPos();
        ground.y = ground.y - m_bodyOffset1b10.y;
        pos = ground;
    } else {
        pos = m_pos1a70;
    }
    param.m_effectId00 = effectId;
    param.m_owner08 = &m_vfx9e0;
    pos.y = pos.y + m_stats0b0.m_centerHeight24c;
    param.m_pos10 = pos;
    param.m_dir20 = Eva::EmMathConst::vW;
    vfx->Play(&param, arg, 0, attach != 0, -1, -1);
}

// 0x1400c2f30: starts or ends effect 0x29 for the local fighter.
void Mob::SetEffect29(int stop, int immediate) {
    MobBattleSys* system = g_mob_battle_sys;
    if (system->Func156190() == 0 && system->Func155F80() == 0) {
        if (g_mob_battle_sys == nullptr || !g_mob_battle_sys->IsLocalPlayer(m_index44)) {
            return;
        }
    }
    MobVfxSystem* vfx = g_mob_vfx_system;
    MobVfxParam param;
    param.m_owner08 = &m_vfx9e0;
    param.m_effectId00 = 0x29;
    param.m_dir20 = Eva::EmMathConst::vW;
    if (stop != 0) {
        if (m_effect29On66d8 != 0) {
            if (immediate == 0) {
                vfx->Play(&param, 0, 6, 1, -1, -1);
            } else {
                vfx->Stop(&param, 0, 6);
            }
            m_effect29On66d8 = 0;
        }
    } else if (m_effect29On66d8 == 0) {
        vfx->Play(&param, 0, 6, 0, -1, -1);
        m_effect29On66d8 = 1;
    }
}

// 0x1400c9430: factor +0xec, raised by level and stars in two quest modes.
float Mob::GetBoostedFactor() {
    float value = m_stats0b0.m_factor0ec;
    if (xv2p_ProtectIsGbbMode() && (MobQuestFlagTest(0xc) != 0 || MobQuestFlagTest(0xd) != 0)) {
        float level = static_cast<float>(m_stats0b0.m_level04c) * 0.125f + 1.25f;
        level = level * level;
        unsigned char stars = m_sub6430.m_flag164;
        float extra;
        if (stars > 1) {
            float count = static_cast<float>(stars - 1);
            extra = count * level * 0.005f + count * 0.5f;
        } else {
            extra = 0.0f;
        }
        float result = (level * 0.005f + extra + 0.5f) * value;
        if (!(result >= 0.0f)) {
            result -= g_mob_round_down;
        }
        return static_cast<float>(static_cast<int>(result));
    }
    return value;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Battle {

// 0x1400e52f0: back to the character's own part set, with the contacts this
// fighter had on the others taken off.
void Mob::SetDefaultBody(int arg) {
    int partSet = m_stats0b0.m_bodyPartSet14;
    if (partSet <= -1 || (m_mode40 != 0 && m_mode40 != 3) || m_sub1fd0.m_kind31c != -1) {
        return;
    }
    MobBody* body = m_body4d8;
    if (partSet != body->vf155()) {
        body->vf58(partSet, 0, 0.0f);
        body->vf01(0.0f, 0);
    }
    PhysVarChar* physics = m_owned4e0;
    if (physics != nullptr) {
        physics->Func141240(1);
        if (physics->Func141500() != 0) {
            MobBattleSys* system = g_mob_battle_sys;
            if (system != nullptr) {
                for (int i = 0; i < 14; ++i) {
                    Mob* mob = system->GetMob(i);
                    if (mob != nullptr && mob != this && mob->vf65() == 0) {
                        int index = m_index44;
                        if (index < 8) {
                            if (index < 0) {
                                index = mob->m_index44;
                            }
                            mob->RemoveContact(index, mob->m_contacts1b30[index]);
                        }
                    }
                }
            }
        }
        physics->Func141280(0);
        physics->Func1412D0(-1, arg);
    } else {
        m_sub1d04.m_value1c = 0x39;
        m_sub1d28.Clear();
        body->vf150(arg);
    }
}

// 0x1400e5870: clears what the old state left behind before the new one starts.
void Mob::SetupState(int state, int arg) {
    m_flags54 &= ~0xc00u;
    if (state != 0x12 && static_cast<unsigned int>(state - 0x33) > 2 && GetCommand() != nullptr) {
        GetCommand()->ResetBcmState();
    }
    m_bad_status.Func104800(state);
    if (state != 0x13 && state != 0x14 && state != 0x17 && state != 0x34) {
        if (state != 1 && state != 0xd) {
            m_obj9d8->Func16210();
        }
        m_obj9d8->Func17380();
    }
    if (m_vfx9e0.m_obj20->m_value08 == 0 && state != 8 && state != 0xb && state != 0x12) {
        m_vfx9e0.m_obj20->Func1023A0();
    }
    if ((MobStateFunc120650(m_sub11d0.m_state3f0) == 0 && MobStateFunc120650(state) != 0) ||
        state == 0 || state == 4 || state == 9 || state == 0x15 || state == 0x19 || state == 0x1a ||
        state == 0x1e || state == 0x2e || state == 0x3f) {
        if (static_cast<unsigned int>(state - 0x28) > 2) {
            g_mob_vfx_system->Func963930(&m_vfx9e0, 0xffffffff, -1);
            g_mob_vfx_system2->Func79C2E0(&m_vfx9e0);
            m_value1a50 = 0;
            if (((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) &&
                (IsLocalPlayer() == 0 || m_sub1fd0.m_value334 == 0) && (m_flags68 & 1) == 0) {
                m_vfx9e0.m_obj20->Func102810();
            }
        } else {
            g_mob_vfx_system->Func963930(&m_vfx9e0, 0x10e4, -1);
            g_mob_vfx_system2->Func79C2E0(&m_vfx9e0);
        }
        if ((m_flags68 & 1) != 0) {
            MobFunc105290(this);
        }
        MobBattleSys* system = g_mob_battle_sys;
        if (system->Func156190() != 0 || system->Func155F80() != 0 ||
            (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44))) {
            if (m_value66d4 != 0 && m_effect29On66d8 != 0) {
                m_effect29On66d8 = 0;
                SetEffect29(0, 0);
            }
        }
    }
    if (MobStateFunc120650(m_sub11d0.m_state3f0) == 0 && MobStateFunc120650(state) != 0) {
        MobModeGate* gate = g_mob_mode_gate;
        if (gate != nullptr && (gate->Func0B9210() == this || gate->Func0B93E0(this) == 1) &&
            gate->Func0B9260(0) == 0) {
            MobGateCamera* camera = gate->GetCamera(0);
            if (camera != nullptr && gate->IsPlaying(0x19) == 1) {
                MobCameraItem item = {};
                item.m_kind08 = 0x19;
                item.m_flags4a |= camera->CanPlay(0x19) ? 0x19 : 0;
                gate->Play(&item, this);
            }
        }
    }
    SetDefaultBody(arg);
    if (MobStateFunc120650(state) != 0 || state == 0 || state == 0x15 || state == 0x19 ||
        state == 0x1a || state == 0x1e) {
        int slot = -1;
        int type = -1;
        int bacId = m_sub11d0.m_bacId0b8;
        if (bacId >= g_mob_skill_bac_bases[0]) {
            for (int i = 0; i < 9; ++i) {
                if (bacId < g_mob_skill_bac_bases[i]) {
                    break;
                }
                slot = i;
            }
        }
        if (static_cast<unsigned int>(slot) <= 8) {
            type = s_skill_types[slot];
        }
        // The running skill, by the short code its data starts with.
        const char* skill = static_cast<const char*>(
            reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
        if (skill != nullptr) {
            int found = 0;
            if (type == 0) {
                found = std::strcmp(skill, "BUL2") == 0;
                if (std::strcmp(skill, "TOS") == 0) {
                    found = 1;
                }
            } else if (type == 1) {
                found = std::strcmp(skill, "BCG") == 0;
                if (std::strcmp(skill, "BSP") == 0) {
                    found = 1;
                }
                if (std::strcmp(skill, "CKD") == 0) {
                    found = 1;
                }
                if (std::strcmp(skill, "ORD") == 0) {
                    found = 1;
                }
            }
            if (found) {
                g_shotManager14157f960->Update(this, 0);
                if (g_mob_battle_sys != nullptr) {
                    g_mob_battle_sys->Func153AC0(m_index44);
                }
            }
        }
        g_shotManager14157f960->Update(this, 2);
    }
    if (MobStateFunc120650(state) != 0 || static_cast<unsigned int>(state - 0x2b) <= 2) {
        m_vfx9e0.m_obj20->Func102AF0(1, 1);
    }
    m_sub11d0.m_value6a8 = nullptr;
    m_sub1888.Clear();
    if (MobFunc120BD0(this) != 0) {
        m_sub_a10.Func10D880();
        if (static_cast<unsigned int>(state - 0x33) <= 1 && m_sub11d0.m_state3f0 != state) {
            m_value286c = 10.0f;
        }
    }
    if (state != 0x12 && m_sub11d0.m_state3f0 == 0x12 && m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
    if (m_sub6430.m_value134 == 1 &&
        (g_mob_battle_sys->m_obj4a80 == nullptr || g_mob_battle_sys->m_obj4a80->Func182870() == 0) &&
        m_body4d8 != nullptr) {
        m_body4d8->vf134();
    }
    // An awoken skill that goes on in the air keeps its charge.
    if (m_sub11d0.m_state3f0 != state &&
        (m_sub11d0.m_state3f0 != 0x12 || state != 0x33 ||
         reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillSlot() !=
             GetCommand()->m_bufferedResultEA0.GetSkillSlot())) {
        m_value2888 = 0;
        std::memset(m_values288c, 0, sizeof(m_values288c));
        m_value28c4 = 0;
        m_value28c8 = 0;
    }
    if (GetCommand() != nullptr && GetCommand()->m_resultE10.m_bcmEntry10 != nullptr &&
        static_cast<int>(GetCommand()->m_resultE10.m_flags00) < 0) {
        m_value2888 = 0;
    }
    m_value1eac = -1.0f;
    m_value1eb0 = -1.0f;
    if (state != 0x34) {
        m_value1f38 = 0;
        m_value1f3c = 0;
        m_value1f40 = 0;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Battle {

// 0x1400c30d0: the direction the root bone of the last action ended in becomes
// the direction of the fighter. 0 when it did not turn.
int Mob::TurnToRoot(int keepPitch) {
    if ((m_flags54 & 0x80) != 0) {
        return 0;
    }
    int node = m_body4d8->GetRootNode(0);
    Eva::Skeleton* skeleton = m_body4d8->GetSkeleton();
    float yaw = 0.0f;
    MobQuatToAngles(&skeleton->GetNodeLocalTransform(node).rotate, nullptr, &yaw);
    float size = yaw;
    *reinterpret_cast<unsigned int*>(&size) &= 0x7fffffff;
    if (size <= g_mob_turn_min) {
        m_flags54 |= 0x80;
        return 0;
    }
    float x = g_mob_forward[0];
    float y = g_mob_forward[1];
    float z = g_mob_forward[2];
    const Eva::EmMatrix& global = skeleton->GetNodeGlobalMatrix(node);
    Eva::EmMatrix basis;
    basis.r[0] = _mm_loadu_ps(global.m[0]);
    basis.r[1] = _mm_loadu_ps(global.m[1]);
    basis.r[2] = _mm_loadu_ps(global.m[2]);
    basis.Row(3) = Eva::EmMathConst::vW;
    {
        Eva::EmVector angles = Eva::EmMathConst::vZero;
        Eva::EmVector rotation = reinterpret_cast<const Eva::EmVector&>(Eva::EmMathConst::qIdentity);
        float pitch = keepPitch != 0 ? m_motion1cb0[2] : angles.x;
        SetRotationFromBasis(&rotation, &basis);
        angles = Eva::EmVector(pitch, angles.y, angles.z, 0.0f);
        Eva::EmVector inverse(-rotation.x, -rotation.y, -rotation.z, rotation.w);
        Eva::EmVector turned = rotation;
        angles = *reinterpret_cast<Eva::EmVector*>(MobQuatMultiply(
            reinterpret_cast<Eva::EmQuat*>(&turned), reinterpret_cast<const Eva::EmQuat*>(&angles)));
        Eva::EmVector result = *reinterpret_cast<Eva::EmVector*>(MobQuatMultiply(
            reinterpret_cast<Eva::EmQuat*>(&angles), reinterpret_cast<const Eva::EmQuat*>(&inverse)));
        m_motion1cb0[3] = result.x;
        m_motion1cb0[2] = result.x;
    }
    MobRotateY(&basis, &basis, std::sin(m_motion1cb0[1]), std::cos(m_motion1cb0[1]));
    Eva::EmVector dir;
    dir.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(x), basis.r[0]),
                                             _mm_mul_ps(_mm_set1_ps(y), basis.r[1])),
                                  _mm_mul_ps(_mm_set1_ps(z), basis.r[2])),
                       basis.r[3]);
    float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length != 0.0f) {
        dir.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), dir.v);
    }
    if (g_mob_battle_sys->Func155E40() != 0 || !IsReplayed()) {
        ApplyDir(&dir, 1);
    }
    m_flags54 |= 0x80;
    return 1;
}

// 0x1400eafd0: moves a fighter that a hit pulls towards a point.
void Mob::ApplyPull(float seconds) {
    Eva::EmVector velocity;
    __m128 target = _mm_loadu_ps(m_pullTarget1ee0.m);
    if (m_pullInAir1ed4 == 0) {
        velocity.v = _mm_mul_ps(_mm_sub_ps(target, m_pos1a70.v), _mm_set1_ps(m_pullSpeed1ef0));
        velocity.y = 0.0f;
    } else {
        Eva::EmVector center = GetPosInline();
        center.y += m_stats0b0.m_centerHeight24c;
        velocity.v = _mm_mul_ps(_mm_sub_ps(target, center.v), _mm_set1_ps(m_pullSpeed1ef0));
    }
    float frames = seconds * 60.0f;
    if (frames > 0.0f) {
        float decay = m_pullDecay1ef4;
        if (decay != 1.0f) {
            // Mean speed over the frames of a speed that shrinks every frame.
            float share = 1.0f - std::pow(decay, frames);
            velocity.v = _mm_div_ps(_mm_div_ps(_mm_mul_ps(_mm_set1_ps(share), velocity.v), _mm_set1_ps(1.0f - decay)),
                                    _mm_set1_ps(frames));
        }
    }
    Move(2, &velocity, &Eva::EmMathConst::vZero, seconds);
    reinterpret_cast<Eva::EmVector&>(m_vec1f00) = velocity;
    float left = std::pow(m_pullDecay1ef4, frames);
    Eva::EmVector rest;
    rest.v = _mm_mul_ps(velocity.v, _mm_set1_ps(left));
    m_velocity1a90 = rest;
}

// 0x1400c9a20: ends a transformation (m_kind31c, -1 for none): part set,
// colours, aura, action speed and the actions that came with it.
void Mob::RevertForm(int hideAura, int keepStatus) {
    static const int s_ghl = MobCharCodeToId("GHL");
    int special = m_stats0b0.m_model0c == s_ghl && m_stats0b0.m_value10 == 5;
    int form = m_sub1fd0.m_kind31c;
    if ((m_stats0b0.m_flags00 & 0x10) == 0) {
        return;
    }
    MobBody* body = m_body4d8;
    if (hideAura != 0) {
        m_vfx9e0.m_obj20->Hide();
    }
    if (body != nullptr) {
        body->vf134();
    }
    int restored = 0;
    if ((m_stats0b0.m_flags00 & 0x40) != 0) {
        Func0E7A00(0);
        m_stats0b0.m_flags00 &= ~0x40u;
        restored = 1;
    }
    if (body != nullptr) {
        if (body->GetFpfVariant() != m_stats0b0.m_partSet08) {
            int value10 = 0;
            if (MobBodyAnim* part = body->vf104(10)) {
                value10 = part->m_value28;
            }
            int value11 = 0;
            if (MobBodyAnim* part = body->vf104(11)) {
                value11 = part->m_value28;
            }
            int value9 = 0;
            if (MobBodyAnim* part = body->vf104(9)) {
                value9 = part->m_value28;
            }
            if (m_sub1fd0.m_kind31c == 0x19 || m_sub1fd0.m_kind31c == 0x1a) {
                m_body4d8->vf27(m_stats0b0.m_partSet08, 2, 1);
            } else if ((m_stats0b0.m_flags00 & 1) != 0 && m_sub1fd0.m_kind31c == 0x1e &&
                       m_stats0b0.m_character04 != 0x68) {
                m_body4d8->vf27(m_stats0b0.m_partSet08, 2, 1);
            } else {
                body->SetPartSet(m_stats0b0.m_partSet08);
            }
            body->vf21(10, value10, 0.0f, 0);
            body->vf21(11, value11, 0.0f, 0);
            body->vf21(9, value9, 0.0f, 0);
        }
        if (special) {
            body->SetPartSet(m_stats0b0.m_partSet08);
        }
    }
    int color;
    int count = GetFormColor(m_sub1fd0.m_kind31c, &color);
    if (count > 0) {
        if (body != nullptr) {
            body->vf43();
            if (m_sub1fd0.m_kind31c == 0x18) {
                m_body4d8->vf132(0x3c, 0, "HAIR_");
                m_body4d8->vf132(0x3c, 0, "eye_");
            }
            if (m_sub1fd0.m_kind31c == 0x19) {
                m_body4d8->vf132(0x43, 0, "HAIR_");
                m_body4d8->vf132(0x43, 0, "eye_");
            }
            if (m_sub1fd0.m_kind31c == 0x1a) {
                m_body4d8->vf132(0xa, 0, "HAIR_");
                m_body4d8->vf132(0xb, 0, "eye_");
            }
            body->vf130(1, "HAIR_");
            body->vf130(1, "eye_");
            body->vf131(1, "HAIR_");
            body->vf131(1, "eye_");
            if (m_sub1fd0.m_kind31c == 0xd) {
                body->vf130(1, "SKIN_");
                body->vf131(1, "SKIN_");
            }
        }
        m_sub1fd0.m_count314 = g_mob_form_color_frames;
        {
            MobVfxParam param;
            param.m_effectId00 = 0x395;
            param.m_owner08 = &m_vfx9e0;
            g_mob_vfx_system->Play(&param, 0, 0, 1, -1, -1);
        }
        {
            MobVfxParam param;
            param.m_effectId00 = 0x396;
            param.m_owner08 = &m_vfx9e0;
            g_mob_vfx_system->Play(&param, 0, 0, 1, -1, -1);
        }
    }
    if (count == 0) {
        if (m_sub1fd0.m_kind31c == 0x1c) {
            if ((m_stats0b0.m_flags00 & 1) != 0) {
                m_body4d8->vf132(0xb, 0, "eye_");
                body->vf130(1, "eye_");
                body->vf131(1, "eye_");
            }
            if (static_cast<unsigned int>(m_stats0b0.m_character04 - 0x64) <= 3) {
                m_body4d8->vf132(5, 0, "HAIR_");
                body->vf130(1, "HAIR_");
                body->vf131(1, "HAIR_");
            }
        }
        if (m_sub1fd0.m_kind31c == 0x1e) {
            if ((m_stats0b0.m_flags00 & 1) != 0) {
                body->vf130(1, "eye_");
                body->vf131(1, "eye_");
            }
            if (static_cast<unsigned int>(m_stats0b0.m_character04 - 0x64) <= 3) {
                m_body4d8->vf132(5, 0, "HAIR_");
                body->vf130(1, "HAIR_");
                body->vf131(1, "HAIR_");
            }
        }
    }
    m_stats0b0.m_factor0d8 = -1.0f;
    m_stats0b0.m_flags00 &= ~0x10u;
    if (g_mob_battle_sys->Func156120(nullptr) == 0 && m_sub11d0.m_state3f0 != 0 && m_sub11d0.m_state3f0 != 0x33 &&
        m_sub11d0.m_state3f0 != 0x34 && (m_stats0b0.m_flags00 & 0x10) != 0) {
        m_sub11d0.m_rate0f8 = m_stats0b0.m_actionRate38;
    } else {
        m_sub11d0.m_rate0f8 = 1.0f;
    }
    m_stats0b0.m_value33c = 0;
    m_stats0b0.m_flags00 &= ~0x180u;
    int state = m_sub11d0.m_state3f0;
    switch (state) {
    case 1:
    case 0xd:
        // Its own idle actions end with the form.
        if (m_stats0b0.m_idleAction30 == m_sub11d0.m_bacId0b8 ||
            m_stats0b0.m_idleActionAir34 == m_sub11d0.m_bacId0b8) {
            ChangeState(state);
        }
        // fall through
    case 2:
        PlayAction(m_sub11d0.m_bacId0b8);
        break;
    case 0x12:
        if (g_mob_battle_sys != nullptr && !g_mob_battle_sys->IsGbbMode() && (m_flags68 & 0x20) != 0) {
            ChangeState(0x17);
        }
        break;
    }
    m_stats0b0.m_idleAction30 = 0;
    m_stats0b0.m_idleActionAir34 = 1;
    m_sub1fd0.m_kind31c = -1;
    m_vfx9e0.m_obj20->Func103570(hideAura);
    if (m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
    if (restored != 0) {
        MobBattleSys* system = g_mob_battle_sys;
        if (system != nullptr && system->Func155F70() != 0 &&
            system->m_subd5e0.Func1A2660(m_sub1fd0.m_kind31c) != 0) {
            system->m_subd5e0.Func1A0EB0(m_index44);
        }
    }
    if (xv2p_ProtectIsGbbMode()) {
        MobQuestCastSlots* cast = reinterpret_cast<MobQuestCastSlots*>(MobFindQuestChara(this));
        if (cast != nullptr) {
            cast->vf52();
        }
    }
    m_sub1fd0.m_value324 = 0;
    if (keepStatus == 0 && static_cast<unsigned int>(form - 0x27) <= 1) {
        if (m_bad_status.m_obj210 != nullptr && m_bad_status.m_obj210->Func114F30(8) != 0) {
            m_bad_status.m_obj210->Func115010(8);
        }
    }
    MobBattleSys* system = g_mob_battle_sys;
    if (system->Func156190() != 0 || system->Func155F80() != 0 ||
        (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44))) {
        m_value66d4 = 0;
        SetEffect29(1, 0);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Battle {

namespace {

// The stick of the pad that Command::m_padD48 points to.
struct MobPadStick {
    unsigned char m_pad000[0x100];
    float m_x100;
    float m_y104;
};

// The start of a BcmEntry, up to the receiver type.
struct MobBcmHead {
    unsigned int m_unk00[19];
    int m_receiverType4c;
};

__forceinline float LengthSquared(const Eva::EmVector& v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// 1 when any category of the mask may be cancelled into now.
__forceinline int CanCancelAny(Command* command, unsigned int mask) {
    for (unsigned int i = 0; i < 32; ++i) {
        unsigned int bit = 1u << i;
        if ((bit & mask) != 0 && command->vf37(bit, 0) != 0) {
            return 1;
        }
    }
    return 0;
}

}  // namespace

__forceinline void Mob::FaceMove(const Eva::EmVector* dir) {
    if (LengthSquared(*dir) != 0.0f) {
        if (g_mob_battle_sys->Func155E40() != 0 || !IsReplayed()) {
            ApplyDir(dir, 0);
        }
    }
}

__forceinline void Mob::Integrate(const Eva::EmVector* step, const Eva::EmVector* accel, float frames) {
    __m128 time = _mm_set1_ps(frames);
    __m128 half = _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(0.5f), accel->v), time), time);
    _mm_storeu_ps(&m_pos1a70.x, _mm_add_ps(_mm_add_ps(_mm_mul_ps(step->v, time), half), m_pos1a70.v));
    m_pos1a70.w = 1.0f;
}

// 0x1400d1a90: moves the fighter for the given time.
void Mob::Move(unsigned int flags, const Eva::EmVector* velocity, const Eva::EmVector* accel, float seconds) {
    seconds = Larger(seconds, 0.0f);
    if (IsRemoteKind() && m_sub11d0.m_state3f0 != 0x34) {
        seconds = seconds > 1.0f / 60.0f ? 1.0f / 60.0f : seconds;
    }
    if ((flags & 0x400) != 0) {
        if (m_descending1b74 != 0 || m_descendingByBoth1b78 != 0) {
            return;
        }
        if (m_ascending1b70 == 0) {
            if (GetCommand()->vf14() != 0 || GetCommand()->vf15() != 0) {
                m_ascending1b70 = 1;
            }
        } else if (GetCommand()->vf15() == 0) {
            m_ascending1b70 = 0;
        }
        if (m_ascending1b70 == 0) {
            return;
        }
    }
    if ((flags & 0x800) != 0) {
        if (m_ascending1b70 != 0) {
            return;
        }
        if (m_descending1b74 == 0) {
            if ((GetCommand()->vf16() != 0 || GetCommand()->vf17() != 0) && GetCommand()->vf17() == 1) {
                m_descending1b74 = 1;
            }
        } else if (GetCommand()->vf17() == 0) {
            m_descending1b74 = 0;
        }
        if (m_descendingByBoth1b78 == 0) {
            if ((GetCommand()->vf16() != 0 || GetCommand()->vf17() != 0) && GetCommand()->vf17() == 0 &&
                GetCommand()->vf15() == 1) {
                m_descendingByBoth1b78 = 1;
            }
        } else if (GetCommand()->vf15() == 0) {
            m_descendingByBoth1b78 = 0;
        }
        if (m_descending1b74 == 0 && m_descendingByBoth1b78 == 0) {
            return;
        }
    }
    m_value1ce4 = (flags >> 7) & 1;
    if (m_value1ce4 != 0 && m_value1ce8 == 0) {
        m_motion1cb0[2] = 0.0f;
        m_motion1cb0[3] = 0.0f;
    }
    m_value1ce8 = (flags >> 15) & 1;
    if ((m_flags54 & 0x200) != 0) {
        flags &= ~0x20u;
    }
    unsigned int mode = flags & 0xf;
    MobPadStick* stick = GetCommand() != nullptr ? reinterpret_cast<MobPadStick*>(GetCommand()->m_padD48) : nullptr;
    Eva::EmVector dir = Eva::EmMathConst::vZero;
    if (stick != nullptr && (flags & 0x10) != 0) {
        dir = Eva::EmVector(stick->m_x100, stick->m_y104, 0.0f, 1.0f);
    }
    float tilt = LengthSquared(dir);
    if (tilt < 0.1f || mode != 4 || m_sub1fd0.m_value098 < 10) {
        m_vec1ae0 = Eva::EmMathConst::vZero;
        m_vec1af0 = Eva::EmMathConst::vZero;
    }
    int turn = 0;
    Eva::EmVector start = m_pos1a70;
    switch (mode) {
    case 1: {
        __m128 at = _mm_loadu_ps(&Eva::EmMathConst::vZero.x);
        float frames = seconds * 60.0f;
        __m128 time = _mm_set1_ps(frames);
        __m128 half = _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(0.5f), accel->v), time), time);
        Eva::EmVector step;
        step.v = _mm_add_ps(at, _mm_add_ps(_mm_mul_ps(velocity->v, time), half));
        step.w = 1.0f;
        MoveLocal(&step);
        break;
    }
    case 2:
        Integrate(velocity, accel, seconds * 60.0f);
        break;
    case 4: {
        if (static_cast<unsigned int>(GetControlKind()) > 1) {
            break;
        }
        int same = 0;
        if (HasTarget()) {
            float length = std::sqrt(tilt);
            if (length != 0.0f) {
                dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(1.0f / length));
            }
            if (dir.x * m_vec1ae0.x + dir.y * m_vec1ae0.y + dir.z * m_vec1ae0.z < g_mob_same_dir) {
                m_vec1ae0 = dir;
                same = 1;
            }
        }
        if (same != 0 || LengthSquared(m_vec1ae0) == 0.0f) {
            Eva::EmVector jump;
            m_vec1af0 = *MobGetJumpDir(&jump, this, g_mob_move_turn);
        }
        Eva::EmVector move = m_vec1af0;
        if ((flags & 0x30) == 0x30 && ((MobIsZero(velocity) != 0 && MobIsZero(accel) != 0) || seconds == 0.0f)) {
            FaceMove(&move);
            return;
        }
        int awokenSkill = 0;
        if (GetCommand() != nullptr) {
            MobBcmHead entry = reinterpret_cast<const MobBcmHead&>(GetCommand()->m_bufferedResultEA0.m_resolvedEntry20);
            awokenSkill = entry.m_receiverType4c == 10;
        }
        if ((flags & 0x20) != 0) {
            int state = m_sub11d0.m_state3f0;
            if (state == 2 || (state == 0x12 && awokenSkill != 0) || state == 0xb || state == 0xc || state == 8) {
                turn = 1;
            }
        }
        if (turn != 0) {
            Eva::EmMatrix basis;
            SetRotationFromAngles(&basis, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
            move.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(g_mob_forward[0]), basis.r[0]),
                                                      _mm_mul_ps(_mm_set1_ps(g_mob_forward[1]), basis.r[1])),
                                           _mm_mul_ps(_mm_set1_ps(g_mob_forward[2]), basis.r[2])),
                                basis.r[3]);
            float length = std::sqrt(LengthSquared(move));
            if (length != 0.0f) {
                move.v = _mm_mul_ps(move.v, _mm_set1_ps(1.0f / length));
            }
            SetDir(&m_vec1af0, 0);
        } else if (m_motion1cb0[2] != 0.0f && HasTarget() && dir.y > 0.0f) {
            // Forward on the stick follows the pitch, at the same speed.
            float s = std::sin(m_motion1cb0[2]);
            float c = std::cos(m_motion1cb0[2]);
            Eva::EmMatrix basis = Eva::EmMathConst::mIdentity;
            basis.m[1][1] = c;
            basis.m[1][2] = s;
            basis.m[2][1] = -s;
            basis.m[2][2] = c;
            Eva::EmVector ahead;
            ahead.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(g_mob_forward[0]), basis.r[0]),
                                                       _mm_mul_ps(_mm_set1_ps(g_mob_forward[1]), basis.r[1])),
                                            _mm_mul_ps(_mm_set1_ps(g_mob_forward[2]), basis.r[2])),
                                 basis.r[3]);
            float speed = std::sqrt(LengthSquared(move));
            move.y = ahead.y;
            float length = std::sqrt(LengthSquared(move));
            if (length != 0.0f) {
                move.v = _mm_mul_ps(move.v, _mm_set1_ps(1.0f / length));
            }
            move.v = _mm_mul_ps(move.v, _mm_set1_ps(speed));
        }
        move.v = _mm_mul_ps(move.v, _mm_set1_ps(-velocity->z));
        Eva::EmVector step;
        step.x = move.x;
        step.y = move.y + velocity->y;
        step.z = move.z;
        step.w = move.w;
        if ((m_flags54 & 0x30) == 0 && m_owned4e0 != nullptr && (m_flags78 & 1) == 0 && (m_flags78 & 2) != 0) {
            // On the ground the step follows the slope.
            Eva::EmVector rotation;
            Eva::EmMatrix slope;
            MobQuatBetween(&rotation, &Eva::EmMathConst::vUp, &m_vec1b00);
            MobQuatToMatrix(&slope, &rotation);
            step.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(step.x), slope.r[0]),
                                                      _mm_mul_ps(_mm_set1_ps(step.y), slope.r[1])),
                                           _mm_mul_ps(_mm_set1_ps(step.z), slope.r[2])),
                                slope.r[3]);
        }
        Integrate(&step, accel, seconds * 60.0f);
        if (turn != 0) {
            return;
        }
        break;
    }
    case 8:
        Func0E2F80(flags, velocity);
        break;
    }
    if ((flags & 0x20) != 0) {
        Eva::EmVector moved;
        Eva::EmVector change;
        change.v = _mm_sub_ps(m_pos1a70.v, start.v);
        moved.x = change.x;
        moved.y = 0.0f;
        moved.z = change.z;
        moved.w = change.w;
        FaceMove(&moved);
    }
}

// 0x1400d04e0: 1 when the skill in a slot may start now: its button category
// can be cancelled into, nothing forbids it, and its command entry passes.
int Mob::CanUseSkill(int slot, int arg) {
    if (slot < 0 || slot >= 9) {
        return 0;
    }
    Command* command = GetCommand();
    if (command == nullptr) {
        return 0;
    }
    switch (slot) {
    case 0:
    case 1:
    case 2:
    case 3:
        if ((m_flags58 & 0x1000) != 0) {
            return 0;
        }
        if (!CanCancelAny(command, 0x201)) {
            if (!CanCancelAny(command, 0x10000)) {
                return 0;
            }
            // Only into another skill than the one that waits.
            if (command->m_skillBcmD58[slot] != nullptr &&
                command->m_bufferedResultEA0.m_bcmFile08 == command->m_skillBcmD58[slot]) {
                return 0;
            }
        }
        break;
    case 4:
    case 5:
        if ((m_flags58 & 0x2000) != 0) {
            return 0;
        }
        if (!CanCancelAny(command, 0x401)) {
            if (!CanCancelAny(command, 0x20000)) {
                return 0;
            }
            if (command->m_skillBcmD58[slot] != nullptr &&
                command->m_bufferedResultEA0.m_bcmFile08 == command->m_skillBcmD58[slot]) {
                return 0;
            }
        }
        break;
    case 6:
        if ((m_flags58 & 0x4000) != 0) {
            return 0;
        }
        if (MobStateFunc120650(m_sub11d0.m_state3f0) != 0 && (m_hitFlags1df8 & 0x1000000) != 0) {
            return 0;
        }
        if (!CanCancelAny(command, 0x1401)) {
            return 0;
        }
        break;
    case 7:
        if ((m_flags58 & 0x8000) != 0) {
            return 0;
        }
        if ((m_flags58 & 0x80000000) != 0) {
            return 0;
        }
        break;
    case 8:
        if ((m_flags58 & 0x8000000) != 0) {
            return 0;
        }
        if ((m_flags58 & 0x10000) != 0) {
            return 0;
        }
        if (arg == 0) {
            if (!CanCancelAny(command, 0x200401)) {
                return 0;
            }
        } else {
            if (!CanCancelAny(command, 0x200000)) {
                return 0;
            }
        }
        if (g_mob_battle_sys != nullptr && !g_mob_battle_sys->IsGbbMode() && (m_flags68 & 0x20) != 0) {
            return 0;
        }
        break;
    }
    if (slot == 4 || slot == 5) {
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[slot].m_data00;
        if (skill != nullptr && std::strcmp(skill->m_code00, "BCG") == 0) {
            if (xv2p_ProtectIsGbbMode() && !MobQuestFunc8176F0()) {
                return 0;
            }
            if (m_stats0b0.HasPartner() != 0) {
                return 0;
            }
            if (g_mob_battle_sys->Func156190() != 0 && g_mob_battle_sys->m_objd548 != nullptr &&
                g_mob_battle_sys->m_objd548->m_valuef8 != 0) {
                return 0;
            }
        }
    }
    const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[slot].m_data00;
    if (skill != nullptr && skill->m_kind36 >= 9 && skill->m_kind36 <= 13) {
        if (!MobQuestFunc817830()) {
            return 0;
        }
        if (xv2p_ProtectIsGbbMode() && (MobQuestFlagTest(12) || MobQuestFlagTest(13)) &&
            !MobQuestFunc818900(this, 0)) {
            return 0;
        }
    }
    if (m_bad_status.m_obj210 != nullptr && m_bad_status.m_obj210->Func114F30(slot) != 0) {
        return 0;
    }
    BcmFile* file = command->m_skillBcmD58[slot];
    BcmEntry* root = file != nullptr ? file->GetRootEntry() : nullptr;
    if (root == nullptr || file == nullptr) {
        return 0;
    }
    for (BcmEntry* entry = file->ResolveOffset(root->m_childOffset34); entry != nullptr;
         entry = file->ResolveOffset(entry->m_siblingOffset30)) {
        if (entry->m_bacId20 >= 0 && vf58(entry->m_bacEntryId1c, entry) != 0 && vf57(file, entry, slot, 0, 1) != 0) {
            return 1;
        }
    }
    return 0;
}

// 0x1400e1a80: what the root bone moved the fighter by, in the world.
Eva::EmVector Mob::GetRootMotion() {
    if (static_cast<unsigned int>(m_value27b8 - 1) <= 1) {
        return Eva::EmMathConst::vZero;
    }
    Eva::EmVector motion = m_vec1ab0;
    MobBodyAnim* anim = m_body4d8->vf104(-1);
    float x;
    float y;
    float z;
    if (anim != nullptr) {
        unsigned int flags = anim->m_flags48;
        if ((flags & 0x8000) != 0) {
            motion = Eva::EmVector(-motion.x, -motion.y, -motion.z, -motion.w);
        }
        x = (flags & 1) == 0 ? 0.0f : motion.x;
        y = (flags & 2) == 0 ? 0.0f : motion.y;
        z = (flags & 4) == 0 ? 0.0f : motion.z;
    } else {
        x = motion.x;
        y = motion.y;
        z = motion.z;
    }
    Eva::EmMatrix basis;
    SetRotationFromAngles(&basis, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
    Eva::EmVector at = reinterpret_cast<const Eva::EmVector&>(Eva::EmMathConst::mIdentity.r[3]);
    at.x = x;
    at.y = y;
    at.z = z;
    basis.r[3] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(at.w), basis.r[3]), _mm_mul_ps(_mm_set1_ps(at.z), basis.r[2])),
                            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(at.y), basis.r[1]), _mm_mul_ps(_mm_set1_ps(at.x), basis.r[0])));
    basis.m[3][3] = 0.0f;
    return basis.Row(3);
}

// 0x1400e6fc0: keeps the record of a fighter this one knocked out.
void Mob::RecordKnockOut(Mob* victim) {
    if (victim == nullptr) {
        return;
    }
    if (victim == this) {
        if (g_mob_battle_sys != nullptr) {
            g_mob_battle_sys->Func157D60(m_index44);
        }
        return;
    }
    int index = victim->m_index44;
    m_knockOutBy1f48[index] = m_index44;
    m_knockedOut1f80[index] = 1;
    ++m_knockOuts1fb8;
    m_knockOutSkill1fbc = -1;
    m_knockOutFlag1fc0 = 0;
    m_knockOutLast1fc4 = index;
    switch (GetSkillType()) {
    case 0:
        m_knockOutSkill1fbc = 0;
        break;
    case 1:
        m_knockOutSkill1fbc = 1;
        break;
    }
    if ((m_flags64 & 0x10) != 0) {
        m_knockOutFlag1fc0 = 1;
    }
    int level = victim->m_stats0b0.m_level04c;
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func155F70() != 0) {
        MobQuestChara* cast = nullptr;
        if (g_mob_battle_sys != nullptr) {
            Mob* mob = g_mob_battle_sys->GetMob(victim->m_index44);
            if (mob != nullptr) {
                MobQuestSys* quest = g_mob_quest_sys;
                if (quest->m_casts960 != nullptr) {
                    int id = mob->m_sub1fd0.m_event_id330;
                    if (id >= 0 && id < quest->m_casts960->GetCount()) {
                        cast = static_cast<MobQuestChara*>(quest->m_casts960->Get(id));
                    }
                }
            }
        }
        // Retail does not test for a missing cast.
        if (cast->m_value358 == 0) {
            level = victim->m_stats0b0.m_value30c - m_stats0b0.m_value30c;
        } else {
            level = -1;
        }
    }
    if (m_knockOutLevel1fcc < level) {
        m_knockOutLevel1fcc = level;
    }
    MobBattleSys* system = g_mob_battle_sys;
    if (system != nullptr) {
        system->Func156FA0();
        system->Func157D40(index);
    }
}

// The skills behind some of the transformations, by the short code their data
// starts with.
static const char* s_super_saiyan_skills[] = {"3XK", "5XK", "0XK"};  // 0x141487b50
static const char* s_evolved_skills[] = {"EVL", "EVS1", "EVS2"};  // 0x141487b68
static const char* s_ultra_skills[] = {"ULA"};  // 0x141487b80
static const char* s_kaioken_skill = "KIN";     // 0x141487b88

// 0x1400cfa40: whether the running skill is one of s_evolved_skills.
int Mob::IsEvolvedSkill() {
    const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill != nullptr) {
        for (unsigned int i = 0; i < 3; ++i) {
            if (std::strcmp(skill, s_evolved_skills[i]) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

// Whether the running skill starts with one of the codes.
__forceinline int Mob::IsRunningSkill(const char** codes, unsigned int count) {
    const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill != nullptr) {
        for (unsigned int i = 0; i < count; ++i) {
            if (std::strcmp(skill, codes[i]) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

// The same for s_ultra_skills, which only count with bit 0 of the flags.
__forceinline int Mob::IsRunningUltraSkill() {
    const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill != nullptr && (m_stats0b0.m_flags00 & 1) != 0) {
        for (unsigned int i = 0; i < 1; ++i) {
            if (std::strcmp(skill, s_ultra_skills[i]) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

// 0x1400e1840: which colour set a transformation gives the hair and the eyes,
// 0 for none. `extra` gets a second value for two of them.
int Mob::GetFormColor(int form, int* extra) {
    static const int s_gok = MobCharCodeToId("GOK");
    static const int s_tg1 = MobCharCodeToId("TG1");
    static const int s_tg2 = MobCharCodeToId("TG2");
    int isGok = m_stats0b0.m_model0c == s_gok;
    int isTg1 = m_stats0b0.m_model0c == s_tg1;
    int isTg2 = m_stats0b0.m_model0c == s_tg2;
    int color = m_stats0b0.m_formColor28;
    *extra = 0;
    switch (form) {
    case 0x18:
    case 0x19:
        color = 9;
        *extra = 2;
        break;
    case 0x1a:
        color = 2;
        break;
    case 0:
    case 1:
    case 8:
    case 9:
    case 0xd:
    case 0x11:
    case 0x12:
    case 0x1b:
        break;
    case 2:
    case 3:
        if ((m_stats0b0.m_flags00 & 1) == 0 && !isTg1 && !isTg2 && color >= 2 && color <= 4) {
            color += 3;
        }
        break;
    case 4:
    case 5:
    case 6:
        color = (m_stats0b0.m_flags00 & 1) != 0 ? 0 : (isGok ? 8 : 0);
        break;
    case 0x14:
        color = 4;
        break;
    case 0x15:
        color = 5;
        break;
    case 7:
    case 0xa:
    case 0x1c:
    case 0x1e:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2a:
        color = 0;
        break;
    default:
        color = 0;
        break;
    }
    return color;
}

// 0x1400c0e80: moves the fighter by a step given in its own directions.
void Mob::MoveLocal(const Eva::EmVector* step) {
    Eva::EmMatrix m = Eva::EmMathConst::mIdentity;
    Eva::EmMatrix basis;
    SetRotationFromAngles(&basis, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
    MobTranslate(&m, step);
    for (int i = 0; i < 4; ++i) {
        m.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m.m[i][0]), basis.r[0]),
                                       _mm_mul_ps(_mm_set1_ps(m.m[i][1]), basis.r[1])),
                            _mm_add_ps(_mm_mul_ps(_mm_set1_ps(m.m[i][2]), basis.r[2]),
                                       _mm_mul_ps(_mm_set1_ps(m.m[i][3]), basis.r[3])));
    }
    MobTranslate(&m, &m_pos1a70);
    const __m128 origin = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_pos1a70.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(origin, origin, 0x00), m.r[0]),
                                                   _mm_mul_ps(_mm_shuffle_ps(origin, origin, 0x55), m.r[1])),
                                        _mm_mul_ps(_mm_shuffle_ps(origin, origin, 0xaa), m.r[2])),
                             m.r[3]);
}

// 0x1400ca320: starts a transformation, the opposite of RevertForm: picks the
// kind (`kind` unless it is -1, else by the part set asked for or by the
// running skill), puts on the part set, colours, idle actions, aura and voice.
void Mob::StartForm(int partSet, int showAura, int kind, int arg5, int arg6, int voiceFromSkill, float seconds) {
    static const int s_ghl = MobCharCodeToId("GHL");
    int isGhl = m_stats0b0.m_model0c == s_ghl;
    static const int s_fig = MobCharCodeToId("FIG");
    int isFig = m_stats0b0.m_model0c == s_fig;
    static const int s_ghm = MobCharCodeToId("GHM");
    int isGhm = m_stats0b0.m_model0c == s_ghm;
    int special = m_stats0b0.m_model0c == s_ghl && m_stats0b0.m_value10 == 5;
    int base = 0;
    bool wasTransformed = ((m_stats0b0.m_flags00 >> 4) & 1) != 0;
    if (wasTransformed) {
        m_vfx9e0.m_obj20->Hide();
        MobBattleSys* system = g_mob_battle_sys;
        if (system->Func156190() != 0 || system->Func155F80() != 0 ||
            (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44))) {
            m_value66d4 = 0;
            SetEffect29(1, 0);
        }
    }
    if (partSet >= 0) {
        switch (partSet) {
        case 100:
            if (IsEvolvedSkill() != 0) {
                m_sub1fd0.m_kind31c = 8;
            } else {
                m_sub1fd0.m_kind31c = m_sub1fd0.m_kind31c == 0x11 ? 0x11 : 0;
            }
            break;
        case 101:
            if (IsEvolvedSkill() != 0) {
                m_sub1fd0.m_kind31c = 9;
            } else {
                m_sub1fd0.m_kind31c = m_sub1fd0.m_kind31c == 0x12 ? 0x12 : 1;
            }
            break;
        case 102:
            if (!isGhl && !isFig) {
                m_sub1fd0.m_kind31c = 2;
            } else {
                m_sub1fd0.m_kind31c = 3;
            }
            break;
        }
    } else if (IsRunningSkill(s_super_saiyan_skills, 3) != 0) {
        m_sub1fd0.m_kind31c = 4;
    } else if (IsEvolvedSkill() != 0) {
        m_sub1fd0.m_kind31c = 7;
    } else if (IsRunningUltraSkill() != 0) {
        m_sub1fd0.m_kind31c = 0xa;
    } else {
        const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
        if (skill != nullptr && std::strcmp(skill, s_kaioken_skill) == 0) {
            m_sub1fd0.m_kind31c = 0xb;
        }
    }
    if (kind != -1) {
        m_sub1fd0.m_kind31c = kind;
    }
    m_sub1fd0.m_value320 = arg6;
    if (Func0E7A00(arg6 + 1) != 0) {
        MobBattleSys* system = g_mob_battle_sys;
        if (system != nullptr && system->Func155F70() != 0 &&
            system->m_subd5e0.Func1A2660(m_sub1fd0.m_kind31c) != 0) {
            system->m_subd5e0.Func1A0EB0(m_index44);
        }
        m_stats0b0.m_flags00 |= 0x40;
    }
    if (m_sub1fd0.m_kind31c == 0xf && MobFunc120880(m_stats0b0.m_model0c) != 0) {
        m_sub1fd0.m_kind31c = 0x13;
    }
    if (partSet >= 0) {
        if (isGhl && m_stats0b0.m_value10 == 3) {
            base = 10;
        }
        int index = base + partSet;
        const MobBcsHeader* bcs = m_files4d0->m_bcs00->m_header08;
        if (bcs != nullptr && bcs->GetPartSet(index) != nullptr) {
            m_body4d8->vf27(m_stats0b0.m_partSet08, 2, 1);
            if (m_sub1fd0.m_kind31c == 2 && (m_stats0b0.m_flags00 & 1) != 0) {
                m_body4d8->vf117(5);
            }
            if (isFig && m_sub1fd0.m_kind31c == 3) {
                m_body4d8->vf109(4, 0);
            }
            if ((m_stats0b0.m_flags00 & 1) != 0 && m_sub1fd0.m_kind31c == 0x1c &&
                (static_cast<unsigned int>(m_stats0b0.m_character04 - 0x64) <= 2 || m_stats0b0.m_character04 == 0x67)) {
                m_body4d8->vf117(5);
            }
            if (m_sub1fd0.m_kind31c == 0x19) {
                m_body4d8->vf27(index, 2, 0);
            } else if (m_sub1fd0.m_kind31c == 0x1a) {
                m_body4d8->vf27(index, 2, 0);
            } else if ((m_stats0b0.m_flags00 & 1) != 0 && m_sub1fd0.m_kind31c == 0x1e) {
                if (m_stats0b0.m_character04 != 0x68) {
                    m_body4d8->vf27(index, 2, 0);
                } else {
                    m_body4d8->SetPartSet(index);
                }
            } else {
                m_body4d8->SetPartSet(index);
            }
        }
        if (special && (m_sub1fd0.m_kind31c == 0 || m_sub1fd0.m_kind31c == 1 || m_sub1fd0.m_kind31c == 3)) {
            m_body4d8->vf109(4, 0);
        }
    }
    switch (m_sub1fd0.m_kind31c) {
    case 0x17:
        m_stats0b0.m_idleAction30 = 0x1c2;
        m_stats0b0.m_idleActionAir34 = 0x1c3;
        break;
    case 0x1c:
        m_stats0b0.m_idleAction30 = 0xd3;
        m_stats0b0.m_idleActionAir34 = 0xd4;
        break;
    case 1:
        if (!isGhm) {
            break;
        }
    case 2:
    case 3:
    case 0xd:
    case 0x16:
        m_stats0b0.m_idleActionAir34 = 0xe1;
        m_stats0b0.m_idleAction30 = 0xe0;
        break;
    }
    int extra;
    int color = GetFormColor(m_sub1fd0.m_kind31c, &extra);
    if (color > 0) {
        if (extra > 0 && static_cast<unsigned int>(m_sub1fd0.m_kind31c - 0x18) <= 1) {
            m_body4d8->vf40(color, extra);
        } else {
            m_body4d8->vf39(color);
        }
        m_body4d8->vf42(0.0f);
        m_sub1fd0.m_color318 = color;
        m_body4d8->vf130(0, "HAIR_");
        m_body4d8->vf130(0, "eye_");
        m_body4d8->vf131(0, "HAIR_");
        m_body4d8->vf131(0, "eye_");
        if (m_sub1fd0.m_kind31c == 0xd) {
            m_body4d8->vf130(0, "SKIN_");
            m_body4d8->vf131(0, "SKIN_");
        }
        if (m_sub1fd0.m_kind31c == 0x18) {
            m_body4d8->vf132(0x3c, 1, "HAIR_");
            m_body4d8->vf132(0x3c, 1, "eye_");
        }
        if (m_sub1fd0.m_kind31c == 0x19) {
            m_body4d8->vf132(0x43, 1, "HAIR_");
            m_body4d8->vf132(0x43, 1, "eye_");
        }
        if (m_sub1fd0.m_kind31c == 0x1a) {
            m_body4d8->vf132(0xa, 1, "HAIR_");
            m_body4d8->vf132(0xb, 1, "eye_");
        }
    }
    if (color == 0) {
        if (m_sub1fd0.m_kind31c == 0x1c) {
            if ((m_stats0b0.m_flags00 & 1) != 0) {
                m_body4d8->vf130(0, "eye_");
                m_body4d8->vf131(0, "eye_");
                m_body4d8->vf132(0xb, 1, "eye_");
            }
            if (static_cast<unsigned int>(m_stats0b0.m_character04 - 0x64) <= 3) {
                m_body4d8->vf130(0, "HAIR_");
                m_body4d8->vf131(0, "HAIR_");
                m_body4d8->vf132(5, 1, "HAIR_");
            }
        }
        if (m_sub1fd0.m_kind31c == 0x1e) {
            if ((m_stats0b0.m_flags00 & 1) != 0) {
                m_body4d8->vf130(0, "eye_");
                m_body4d8->vf131(0, "eye_");
            }
            if (static_cast<unsigned int>(m_stats0b0.m_character04 - 0x64) <= 3) {
                m_body4d8->vf130(0, "HAIR_");
                m_body4d8->vf131(0, "HAIR_");
                m_body4d8->vf132(5, 1, "HAIR_");
            }
        }
    }
    m_sub1fd0.m_count314 = 0;
    if ((m_stats0b0.m_flags00 & 1) != 0) {
        int effect = -1;
        switch (m_sub1fd0.m_kind31c) {
        case 0:
        case 1:
        case 2:
            effect = 0x395;
            break;
        case 0xa:
            effect = 0x396;
            break;
        }
        if (effect != -1) {
            MobVfxParam param;
            param.m_effectId00 = effect;
            param.m_owner08 = &m_vfx9e0;
            g_mob_vfx_system->Play(&param, 0, -1, 1, -1, -1);
            if (m_bad_status.m_obj1f8 != nullptr) {
                m_bad_status.m_obj1f8->Func11CCB0();
            }
        }
    }
    m_stats0b0.m_factor0d8 = m_stats0b0.m_formRate2c;
    m_stats0b0.m_flags00 |= 0x10;
    if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 2) {
        SetActionRate(1.0f);
    }
    m_stats0b0.m_value33c = 0;
    if (m_sub1fd0.m_kind31c == 0x28) {
        m_stats0b0.m_flags00 |= 0x100;
    } else {
        m_stats0b0.m_flags00 &= ~0x100u;
    }
    if (arg5 != 0) {
        m_stats0b0.m_flags00 |= 0x80;
    } else {
        m_stats0b0.m_flags00 &= ~0x80u;
    }
    MobBattleObj4AB8* voices = MobGetBattleObj4AB8();
    if (voices != nullptr) {
        int index = m_index44;
        int voice = 0;
        if (g_mob_battle_sys->IsGbbMode() != 0) {
            index = m_sub1fd0.m_event_id330;
        }
        if (static_cast<unsigned int>(m_sub1fd0.m_kind31c - 4) <= 2) {
            voice = 0x10;
            if (m_sub1fd0.m_color318 != 8) {
                voice = 0x11;
            }
        }
        if (static_cast<unsigned int>(m_sub1fd0.m_kind31c - 0x27) <= 2 && wasTransformed) {
            if (m_bad_status.m_obj1f8 != nullptr) {
                m_bad_status.m_obj1f8->Func11CCB0();
            }
            if (static_cast<unsigned int>(GetControlKind()) <= 1) {
                voices->Func68F70(index);
            }
        }
        if (voiceFromSkill != 0) {
            const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[8].m_data00;
            if (skill != nullptr) {
                int id = skill->m_voice38;
                if (skill->m_firstKind3a > -1) {
                    id += m_sub1fd0.m_kind31c - skill->m_firstKind3a;
                }
                voices->Func69560(index, id, voice);
            }
        } else {
            voices->Func69440(index, this, voice);
        }
    }
    if (showAura != 0) {
        m_vfx9e0.m_obj20->Func102950();
    }
    if (m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
    if (xv2p_ProtectIsGbbMode() != 0) {
        MobQuestCastSlots* cast = reinterpret_cast<MobQuestCastSlots*>(MobFindQuestChara(this));
        if (cast != nullptr) {
            cast->vf51(partSet, 0);
        }
    }
    // 60 frames a second, as 16.16 fixed point.
    m_sub1fd0.m_value324 = static_cast<unsigned int>(seconds * (60.0f * 65536.0f));
    if (m_sub1fd0.m_kind31c == 0x28) {
        MobBattleSys* system = g_mob_battle_sys;
        if (system->Func156190() != 0 || system->Func155F80() != 0 ||
            (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44))) {
            m_value66d4 = 1;
            SetEffect29(0, 0);
        }
    }
}

// 0x1400c7fc0
void* Mob::Func0C7FC0() {
    return m_files4d0->Func113D30();
}

// 0x1400c7fd0
float Mob::GetValue6694() const {
    return m_value6694;
}

// 0x1400c8280
float Mob::GetSwayCost() const {
    return m_sub6430.m_swayCost204;
}

// 0x1400c8290
const MobBcsHeader* Mob::GetBcs() const {
    return m_files4d0->m_bcs00->m_header08;
}

// 0x1400c8360
unsigned int Mob::Func0C8360() const {
    return m_obj3f0->m_value10;
}

// 0x1400c8370: the height the BCS file gives, with a margin.
float Mob::GetBcsHeight() const {
    return m_files4d0->m_bcs00->m_header08->m_value44 + 0.15f;
}

// 0x1400c8530
float Mob::GetCeilingHeight() const {
    return m_owned4e0 != nullptr ? m_owned4e0->m_ceilingHeightb4 : 0.0f;
}

// 0x1400c8650
MobSkillOverride* Mob::GetOverride() {
    if (m_sub6430.m_overridden16c != 0) {
        return reinterpret_cast<MobSkillOverride*>(m_sub6430.m_override170);
    }
    return nullptr;
}

// 0x1400c8670
int Mob::GetOverrideSlot() const {
    return m_sub6430.m_overrideSlot1e0;
}

// 0x1400c8680
int Mob::GetOverrideValue1e4() const {
    return m_sub6430.m_value1e4;
}

// 0x1400c8690
int Mob::GetOverrideValue1ec() const {
    return m_sub6430.m_value1ec;
}

// 0x1400c86a0
unsigned __int64 Mob::GetOverrideValue1f0() const {
    return m_sub6430.m_value1f0;
}

// 0x1400c86b0
int Mob::GetOverrideValue1e8() const {
    return m_sub6430.m_value1e8;
}

// 0x1400c86c0
int Mob::GetOverrideValue168() const {
    return m_sub6430.m_value168;
}

// 0x1400c86d0
int Mob::GetValue662c() const {
    return m_sub6430.m_value1fc;
}

// 0x1400c86e0
int Mob::GetValue6628() const {
    return m_sub6430.m_value1f8;
}

// 0x1400c86f0: the short code of the running skill.
const char* Mob::GetSkillCode() const {
    return static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
}

// 0x1400c8740
int Mob::GetRunningSkillKind() const {
    const MobStatsB0::SkillData* skill = static_cast<const MobStatsB0::SkillData*>(
        reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill == nullptr) {
        return -1;
    }
    return static_cast<short>(skill->m_kind36);
}

// 0x1400c8a10
int Mob::GetKnockOutLevel() const {
    return m_knockOutLevel1fcc;
}

// 0x1400c8a70
MobRelation* Mob::GetActionMapper() {
    return m_bad_status.m_relation1e8 != nullptr ? m_bad_status.m_relation1e8 : &g_mob_default_relation;
}

// 0x1400c8a90
const MobRelation* Mob::GetRelation() const {
    const MobRelation* relation = m_bad_status.m_relation1e8;
    if (relation == nullptr) {
        return &g_mob_default_relation;
    }
    return relation;
}

// 0x1400c8ab0
MobSub63F0* Mob::GetSub63f0() {
    return &m_sub63f0;
}

// 0x1400c8ac0
int Mob::GetKnockOutCount() const {
    return m_knockOuts1fb8;
}

// 0x1400c8ad0
int Mob::GetKnockOutBy(int index) const {
    if (static_cast<unsigned int>(index) >= 14) {
        return -1;
    }
    return m_knockOutBy1f48[index];
}

// 0x1400c8af0
float Mob::GetValue6570() const {
    return m_sub6430.m_value140;
}

// 0x1400c8b60
void* Mob::GetPhysWorld() {
    return GetMobPhysWorld();
}

// 0x1400c8b90
int Mob::GetFormValue320() const {
    return m_sub1fd0.m_value320;
}

// 0x1400c8ba0
int Mob::GetFormColorSet() const {
    return m_sub1fd0.m_color318;
}

// 0x1400c8bb0: the running transformation, -1 for none.
int Mob::GetFormKind() const {
    return m_sub1fd0.m_kind31c;
}

// 0x1400c8bc0
void* Mob::GetPad() const {
    return m_state4e8 != nullptr ? m_state4e8->m_padd48 : nullptr;
}

// 0x1400c8be0
float Mob::GetHp() const {
    return m_stats0b0.m_hp0bc;
}

// 0x1400c90b0
int Mob::GetLastKnockOut() const {
    return m_knockOutLast1fc4;
}

// 0x1400c90c0
int Mob::GetKnockOutSkill() const {
    return m_knockOutSkill1fbc;
}

// 0x1400c9280
int Mob::GetValue1f34() const {
    return m_value1f34;
}

// 0x1400c9290: how far the fighter moved this frame.
Eva::EmVector Mob::GetFrameMove() const {
    return m_vec1ad0;
}

// 0x1400c93d0
Mob* Mob::GetTargetPlayer() {
    if (m_slot27cc < 0) {
        return nullptr;
    }
    return g_mob_battle_sys->GetMob(m_slot27cc);
}

// 0x1400c9400
unsigned int Mob::GetPortraitA(int index) const {
    return m_portrait9a4[index];
}

// 0x1400c9410
unsigned int Mob::GetPortraitC(int index) const {
    return m_portrait9c4[index];
}

// 0x1400c9420
unsigned int Mob::GetPortraitB(int index) const {
    return m_portrait9b4[index];
}

// 0x1400c9570: the share of the stamina that is left.
float Mob::GetStaminaRate() {
    float full = GetBoostedFactor();
    return full > 0.0f ? m_sub1fd0.m_stamina338 / full : 0.0f;
}

// 0x1400c95c0
short Mob::GetReflectLevel() const {
    return m_sub6430.m_value224;
}

// 0x1400c95d0
short Mob::GetCounter18Level() const {
    return m_sub6430.m_counter238.m_level00;
}

// 0x1400c95e0
short Mob::GetCounter16Level() const {
    return m_sub6430.m_counter20c.m_level00;
}

// 0x1400c9680
float Mob::GetStageReturnTime() const {
    return m_stageReturnTime66a0;
}

// 0x1400c9690
float Mob::GetStageReturnTotal() const {
    return m_stageReturnTotal66a4;
}

// 0x1400c9730
MobSubC0050* Mob::GetLinkA(int index) {
    return &m_arr2358[index];
}

// 0x1400c9750
MobSubC0050* Mob::GetLinkB(int index) {
    return &m_arr2518[index];
}

// 0x1400c98d0
int Mob::GetValue66d0() const {
    return m_value66d0;
}

// 0x1400c98e0
float Mob::GetFloorHeight() const {
    if ((m_sub1cf0.m_flags04 & 2) != 0) {
        return m_sub1cf0.m_height00;
    }
    return m_owned4e0 != nullptr ? m_owned4e0->m_floorHeightd8 : -9999.0f;
}

// 0x1400c9a10
int Mob::GetValue6510() const {
    return m_sub6430.m_value0e0;
}

// 0x1400cf740
int Mob::GetSlotCount() const {
    return m_sub1fd0.m_slot_count2e8;
}

// 0x1400cf790
int Mob::IsFlag78Bit18() const {
    return (m_flags78 >> 18) & 1;
}

// 0x1400cf9e0
int Mob::GetValue1a50() const {
    return m_value1a50;
}

// 0x1400cf9f0
int Mob::HasSkillTelemetry() const {
    return m_sub6430.m_overridden16c != 0 && m_sub6430.m_value1f0 != 0;
}

// 0x1400cfa10
int Mob::IsSkillSealed(int slot) {
    if (static_cast<unsigned int>(slot) <= 8 && m_bad_status.m_obj210 != nullptr && m_bad_status.m_obj210->Func114F30(slot) != 0) {
        return 1;
    }
    return 0;
}

// 0x1400cffb0
int Mob::GetValue6560() const {
    return m_sub6430.m_value130;
}

// 0x1400cffc0
int Mob::IsOutOfKi() const {
    return m_stats0b0.m_ki05c <= 0.0f;
}

// 0x1400cffd0
int Mob::GetStat304() const {
    return m_stats0b0.m_value304;
}

// 0x1400d01c0
int Mob::GetKnockOutFlag() const {
    return m_knockOutFlag1fc0;
}

// 0x1400d02b0
int Mob::IsPortraitDrawn() const {
    return m_portrait_drawn9d4;
}

// 0x1400d02c0
int Mob::GetValue2310() const {
    return m_sub1fd0.m_value340;
}

// 0x1400d02f0
int Mob::ReflectsSuper() const {
    return m_sub6430.m_super228;
}

// 0x1400d0300
int Mob::ReflectsUltimate() const {
    return m_sub6430.m_ultimate22c;
}

// 0x1400d0310
int Mob::GetValue2304() const {
    return m_sub1fd0.m_value334;
}

// 0x1400d0320
int Mob::Counter18Super() const {
    return m_sub6430.m_counter238.m_super04;
}

// 0x1400d0330
int Mob::Counter18Ultimate() const {
    return m_sub6430.m_counter238.m_ultimate08;
}

// 0x1400d0340
int Mob::Counter16Super() const {
    return m_sub6430.m_counter20c.m_super04;
}

// 0x1400d0350
int Mob::Counter16Ultimate() const {
    return m_sub6430.m_counter20c.m_ultimate08;
}

// 0x1400d0360
int Mob::IsStageReturning() const {
    return m_stageReturning669c;
}

// 0x1400d03e0: 0 in five of the states.
int Mob::IsTargetable() const {
    switch (m_sub11d0.m_state3f0) {
    case 0x33:
    case 0x34:
    case 0x49:
    case 0x4b:
    case 0x4d:
        return 0;
    }
    return 1;
}

// 0x1400d0410
int Mob::GetValue2354() const {
    return m_sub2328.m_value2c;
}

// 0x1400d0420
int Mob::GetValue6558() const {
    return m_sub6430.m_value128;
}

// 0x1400d0e60
int Mob::IsOverFloor() const {
    if ((m_sub1cf0.m_flags04 & 2) != 0) {
        return 1;
    }
    return m_owned4e0 != nullptr ? m_owned4e0->m_hasFloord4 : 0;
}

// 0x1400d18a0
void Mob::Func0D18A0() {
    m_obj9d8->Func1158D0();
}

// 0x1400d18b0
void Mob::Func0D18B0() {
    m_obj9d8->Func115D70();
}

// 0x1400d5390
void Mob::SetHitstopFlash(float frames) {
    if (frames < 0.0f) {
        m_value1ea8 = -1.0f;
    } else if (frames > m_value1ea8) {
        m_value1ea8 = frames;
    }
}

// 0x1400d53c0
int Mob::EndSsp(int bacId) {
    m_sub1fd0.m_id30c = MobStateFunc120040(bacId);
    return 0x12;
}

// 0x1400d53f0
int Mob::StartSspSkill(int bacId) {
    m_sub1fd0.m_id30c = bacId;
    return 0x12;
}

// 0x1400d5400
int Mob::FailSsp(int bacId) {
    m_sub1fd0.m_id30c = MobStateFunc120050(bacId);
    return 0x12;
}

// 0x1400d5570
void Mob::Func0D5570() {
    m_bad_status.m_hook1f0->Func06FFE0();
}

// 0x1400d5580
void Mob::Func0D5580() {
    vf26();
}

// 0x1400d5590
void Mob::ClearValue6694() {
    m_value6694 = 0.0f;
}

// 0x1400d55a0
void Mob::ClearForcedState() {
    m_forcedState287c = -1;
    m_value2878 = 0;
    m_value2880 = 0;
    m_value2884 = 0;
}

// 0x1400d55c0
void Mob::ResetWarp() {
    m_sub1bf0.Reset();
}

// 0x1400d5630
void Mob::RestoreRadius() {
    if (m_owned4e0 != nullptr) {
        m_owned4e0->SetRadius(m_phys_value641c);
    }
}

// 0x1400d57f0
void Mob::Func0D57F0() {
    m_sub1d04.m_value1c = 0x39;
    m_sub1d28.Clear();
}

// 0x1400d6380
void Mob::StopMovement() {
    ResetMovement();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A08C0();
    }
}

// 0x1400d6f10
void Mob::ClearStageReturn() {
    m_stageReturning669c = 0;
    m_stageReturnTime66a0 = 0.0f;
    m_stageReturnTotal66a4 = 0.0f;
}

// 0x1400d6f20
void Mob::Func0D6F20() {
    m_unk2730 = 0;
    m_value2734 = 1;
}

// 0x1400d6f40
void Mob::ResetSpeedScales() {
    m_sub2328.m_scale20 = 1.0f;
    m_sub2328.m_scale24 = 1.0f;
    m_sub2328.m_scale28 = 1.0f;
}

// 0x1400d6f60
void Mob::Func0D6F60() {
    m_sub1fd0.Func10F940();
}

// 0x1400d7100
void Mob::SetValue6638(float value) {
    m_sub6430.m_value208 = value;
}

// 0x1400d7110
void Mob::SetSwayCost(float value) {
    m_sub6430.m_swayCost204 = value;
}

// 0x1400d7120
void Mob::SetValue6568(int value) {
    m_sub6430.m_value138 = value;
}

// 0x1400d86c0: frames to seconds.
void Mob::SetValue63e8(int frames) {
    m_value63e8 = static_cast<float>(frames) * (1.0f / 60.0f);
}

// 0x1400d8e30
void Mob::SetFpfValue(int value) {
    m_sub6430.m_value12c = value;
}

// 0x1400d8e40
void Mob::SetValue6564(int value) {
    m_sub6430.m_value134 = value;
}

// 0x1400d8e50
void Mob::SetKnockOutCount(int count) {
    m_knockOuts1fb8 = count;
}

// 0x1400d8e60
void Mob::SetVec6580(const Eva::EmVector* value) {
    reinterpret_cast<Eva::EmVector&>(m_sub6430.m_vec150) = *value;
}

// 0x1400d8e70
void Mob::SetValue6570(float value) {
    m_sub6430.m_value140 = value;
}

// 0x1400d8e80
void Mob::SetValue6560(int value) {
    m_sub6430.m_value130 = value;
}

// 0x1400d9280
void Mob::Func0D9280(int value) {
    m_obj9d8->m_value260 = value;
}

// 0x1400d95d0
void Mob::SetHp(float value) {
    m_stats0b0.m_hp0bc = value;
}

// 0x1400d95e0
void Mob::SetValue1f3c(float value) {
    m_value1f3c = value;
    m_value1f38 = value > 0.0f;
}

// 0x1400d9600
void Mob::SetValue1f34(int value) {
    m_value1f34 = value;
}

// 0x1400d9610
void Mob::SetValue1f40(int value) {
    m_value1f40 = value;
}

// 0x1400d9910
void Mob::ClearRadius() {
    if (m_owned4e0 != nullptr) {
        m_owned4e0->SetRadius(99999.0f);
    }
}

// 0x1400d9d10
void Mob::SetCounter18(short level, int super, int ultimate) {
    m_sub6430.m_counter238.m_level00 = level;
    m_sub6430.m_counter238.m_super04 = super;
    m_sub6430.m_counter238.m_ultimate08 = ultimate;
}

// 0x1400d9d30
void Mob::SetCounter16(short level, int super, int ultimate) {
    m_sub6430.m_counter20c.m_level00 = level;
    m_sub6430.m_counter20c.m_super04 = super;
    m_sub6430.m_counter20c.m_ultimate08 = ultimate;
}

// 0x1400d9d50
void Mob::SetStageReturn(int on, float time, float total) {
    m_stageReturning669c = on;
    m_stageReturnTime66a0 = time;
    m_stageReturnTotal66a4 = total;
    if (time > total) {
        m_stageReturnTime66a0 = total;
    }
}

// 0x1400d9d80
void Mob::SetTargetSlot(const Mob* target, int slot) {
    if (target != nullptr && slot >= 0) {
        m_sub1fd0.m_target_mode164 = 2;
        m_sub1fd0.m_value170 = 1;
        m_sub1fd0.m_value174 = 1;
        m_sub1fd0.m_value0d8 = slot;
    }
}

// 0x1400d9db0
void Mob::SetValue2354(int value) {
    m_sub2328.m_value2c = value;
}

// 0x1400d9dc0
void Mob::SetValue6558(int value) {
    m_sub6430.m_value128 = value;
}

// 0x1400d9dd0
void Mob::SetValue6630(int value) {
    m_sub6430.m_value200 = value;
}

// 0x1400d9de0
void Mob::SetValue66d0(int value) {
    m_value66d0 = value;
}

// 0x1400d9df0
void Mob::Func0D9DF0() {
    m_sub1d04.Func10B3A0();
}

// 0x1400d9e00
void Mob::SetValues6628(int a, int b) {
    m_sub6430.m_value1f8 = a;
    m_sub6430.m_value1fc = b;
}

// 0x1400da160
int Mob::GetSkillKind(int slot) const {
    if (static_cast<unsigned int>(slot) <= 8) {
        int kind = -1;
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[slot].m_data00;
        if (skill != nullptr) {
            kind = static_cast<short>(skill->m_kind36);
        }
        return kind;
    }
    return -1;
}

// 0x1400da190
int Mob::GetSkillSlotType(int slot) const {
    if (static_cast<unsigned int>(slot) <= 8) {
        return s_skill_types[slot];
    }
    return -1;
}

__forceinline int Mob::IsReallyDefeated() {
    MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
    return cast != nullptr && (cast->m_flags2fc & 0x200) == 0 && cast->m_value358 != 0 &&
           (cast->m_flags304 & 0x804) == 0 && m_stats0b0.m_value50 <= 0.0f && m_stats0b0.m_factor054 > 0.0f;
}

// 0x1400c1070
void Mob::vf64(int keepControl) {
    if (IsReallyDefeated()) {
        return;
    }
    m_flags54 &= ~0x8000000u;
    m_flags74 &= ~0x800u;
    if (xv2p_ProtectIsGbbMode() != 0) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->vf49();
        }
    }
    if (keepControl == 0) {
        if (MobQuestFlagTest(0xc) == 0 && MobQuestFlagTest(0xd) == 0) {
            m_flags78 &= ~0x10u;
            m_state4e8->Reset(1);
        } else {
            m_flags78 |= 0x10;
            m_state4e8->Reset(0);
        }
        m_flags78 &= 0xfffffcff;
        if (m_owned4e0 != nullptr) {
            m_flags78 &= ~1u;
        }
        m_flags78 &= ~0x20000u;
    }
}

// 0x1400c82f0: slot of an equipped skill, -1 when it is not there.
int Mob::FindSkill(int type, int id) const {
    const MobStatsB0::Skill* skills = m_stats0b0.GetSkills();
    for (int i = 0; i < 9; ++i) {
        const MobStatsB0::SkillData* skill = skills[i].m_data00;
        if (skill != nullptr && type == skill->GetType() && id == static_cast<short>(skill->m_id0a)) {
            return i;
        }
    }
    return -1;
}

// 0x1400c8700: slot of the skill the action belongs to, or -1.
int Mob::GetSkillSlot() const {
    const int bacId = m_sub11d0.m_bacId0b8;
    int slot = -1;
    if (bacId >= g_mob_skill_bac_bases[0]) {
        for (int i = 0; i < 9; ++i) {
            if (bacId < g_mob_skill_bac_bases[i]) {
                break;
            }
            slot = i;
        }
    }
    return slot;
}

// 0x1400c87f0
int Mob::GetRunningSkillIndex() const {
    const MobStatsB0::SkillData* skill = static_cast<const MobStatsB0::SkillData*>(
        reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill == nullptr) {
        return -1;
    }
    const int kind = skill->GetKind();
    return static_cast<short>(skill->m_id08) - MobSkillFunc2C5B70(kind);
}

// 0x1400c8840: the line said for the transformation of the running skill.
int Mob::GetFormVoice() const {
    const MobStatsB0::SkillData* skill = static_cast<const MobStatsB0::SkillData*>(
        reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill == nullptr) {
        return -1;
    }
    int offset = 0;
    if (skill->m_firstKind3a > -1) {
        offset = m_sub1fd0.m_kind31c - skill->m_firstKind3a;
    }
    return skill->m_voice38 + offset;
}

// 0x1400c8a20
int Mob::GetVec1f20(Eva::EmVector* out) const {
    switch (m_sub11d0.m_state3f0) {
    case 0xe:
    case 0x11:
    case 0x1f:
    case 0x20:
    case 0x21:
    case 0x22:
        if (reinterpret_cast<const float*>(&m_value1e38)[1] > 0.0f) {
            *out = m_vec1f20;
            return 1;
        }
        break;
    }
    *out = Eva::EmMathConst::vW;
    return 0;
}

// 0x1400c9520
unsigned int Mob::GetIdMask2328() const {
    unsigned int mask = 0;
    for (int id : m_sub2328) {
        mask |= 1u << id;
    }
    return mask & 0x7fffffff;
}

// 0x1400c9770: first action of the ultimate skill whose command has kind 3, else 0x1f4.
int Mob::GetCounterAction() const {
    const MobState4E8* state = m_state4e8;
    for (int i = 4; i <= 5; ++i) {
        if (m_sub11d0.m_sets50[i] != nullptr) {
            const MobCommandTable* table = state->m_commandsd58[i];
            if (table != nullptr && table->m_count08 > 0) {
                const unsigned char* entries = table->GetEntries();
                if (entries != nullptr && *reinterpret_cast<const int*>(entries + 0xbc) == 3) {
                    return g_mob_skill_bac_bases[i];
                }
            }
        }
    }
    return 0x1f4;
}

// 0x1400cf750
int Mob::IsLockedOn(const Mob* mob) const {
    int locked = 0;
    if (m_sub1fd0.GetTarget() == mob) {
        locked = m_sub1fd0.m_value230 == 2;
    }
    return locked;
}

// 0x1400cf7a0: 1 unless a living quest cast has no health left.
int Mob::IsNotDefeated() {
    return !IsReallyDefeated();
}

// 0x1400cfb30
int Mob::IsState54InMode() {
    if (g_mob_battle_sys->Func155F70() != 0 && m_sub11d0.m_state3f0 == 0x54) {
        return 1;
    }
    return 0;
}

// 0x1400cfeb0
int Mob::IsLowHealthFlag200() const {
    if ((m_flags60 & 0x200) != 0 && m_stats0b0.m_value50 > 0.0f &&
        m_stats0b0.m_value50 / m_stats0b0.m_factor054 * 100.0f <= m_sub6430.m_value208) {
        return 1;
    }
    return 0;
}

// 0x1400cfef0
int Mob::IsLowHealthFlag10() const {
    if ((m_flags60 & 0x10) != 0 && m_stats0b0.m_value50 > 0.0f &&
        m_stats0b0.m_value50 / m_stats0b0.m_factor054 * 100.0f <= m_sub6430.m_value208) {
        return 1;
    }
    return 0;
}

// 0x1400d0150
int Mob::IsUntouchable() {
    if ((m_flags58 & 0x400) != 0) {
        return 0;
    }
    if (vf77(-1) == 0) {
        return 1;
    }
    if ((m_flags70 & 0x20000) != 0 && MobStateFunc120650(m_sub11d0.m_state3f0) != 0) {
        return 0;
    }
    return m_invincibleTime1e98 > 0.0f;
}

// 0x1400d01d0
int Mob::IsStaminaBreakStarting() {
    if (m_mode40 == 2) {
        return Func0BC3F0();
    }
    if (m_sub1fd0.m_breakTime2f8 > 0.0f && m_stats0b0.m_factor2fc * 60.0f > m_sub1fd0.m_breakTotal2fc) {
        return 1;
    }
    return 0;
}

// 0x1400d0270
int Mob::HasLink(int id) const {
    return FindLink(id) != nullptr;
}

// 0x1400d25b0: a movement per frame as a speed per second (GUESS).
MobVec4 Mob::ToFrameSpeed(const MobVec4& move) const {
    MobVec4 speed;
    speed.Set(reinterpret_cast<const Eva::EmVector&>(move));
    if (m_seconds80 > 0.0f) {
        _mm_storeu_ps(speed.m, _mm_div_ps(_mm_loadu_ps(speed.m), _mm_set1_ps(m_seconds80 * 60.0f)));
    }
    return speed;
}

// 0x1400d2f60
void Mob::PlayBodyMotion(int motion) {
    m_body4d8->vf124(0, motion, 0.0f, 0, 0.0f, 0, 0.0f);
}

// 0x1400d4be0
void Mob::vf69(void* data) {
    if ((m_flags78 & 0x200) != 0) {
        return;
    }
    if (g_mob_battle_sys->GetLocalPlayers()->Func928F0() == 0) {
        GetControlKind();
    }
    if ((m_flags54 & 0x2000) == 0) {
        m_sub11d0.m_data018 = data;
        m_sub11d0.Invoke(&MobSub11D0::vf05);
    }
}

// 0x1400d50c0
void Mob::ClearTargetSlots() {
    if (m_sub1fd0.m_slot_count2e8 != 0) {
        for (MobSub1FD0::Slot& slot : m_sub1fd0.m_slots240) {
            slot.m_lo = 0;
            slot.m_hi = 0;
            slot.m_id = -1;
        }
        m_sub1fd0.m_slot_count2e8 = 0;
        m_sub1fd0.m_id2ec = -1;
    }
}

// 0x1400d5110
void Mob::Func0D5110(int index) {
    m_body4d8->vf25(index + 0x42);
    m_body4d8->vf25(index + 0x50);
    MobBattleSys* system = g_mob_battle_sys;
    for (int i = 0; i < 2; ++i) {
        system->Func158040(m_index44, i, index, 0);
    }
}

// 0x1400d5350
void Mob::SetMoveSpeed(float a, float b) {
    if (a < 0.0f) {
        m_value1eac = -1.0f;
        m_value1eb0 = -1.0f;
    } else {
        if (a > m_value1eac) {
            m_value1eac = a;
        }
        if (b > m_value1eb0) {
            m_value1eb0 = b;
        }
    }
}

// 0x1400d5530
void Mob::ClearList2840() {
    m_list2840.Clear();
    m_unk2850 = nullptr;
    m_unk2858 = nullptr;
    m_unk2860 = nullptr;
}

// 0x1400d5790
void Mob::ClearPair2850(int a, int b) {
    if (m_index44 == a || m_index44 == b) {
        m_list2840.Clear();
        m_unk2850 = nullptr;
        m_unk2858 = nullptr;
        m_unk2860 = nullptr;
    } else {
        reinterpret_cast<int*>(&m_unk2850)[a] = 0;
        reinterpret_cast<int*>(&m_unk2850)[b] = 0;
    }
}

// 0x1400d9990
void Mob::SetControl(int enable) {
    if (enable != 0) {
        m_flags78 &= ~0x10u;
        m_state4e8->Reset(1);
    } else {
        m_flags78 |= 0x10;
        m_state4e8->Reset(0);
    }
}

// 0x1400df080
void Mob::ClearList6678(int a, int b) {
    m_list6678.Func0C0110(&a)->Func0C0070(&b) = 0;
}

// 0x1400e6090
void Mob::Func0E6090() {
    for (int i = 0; i < 7; ++i) {
        m_motion1cb0[i] = 0.0f;
    }
    m_dir1cd0.Set(Eva::EmVector(0.0f, 0.0f, -1.0f, 0.0f));
    m_value1ce8 = 0;
    m_value1ce0 = 0.5f;
    m_value1ce4 = 0;
    if (m_body4d8 != nullptr) {
        m_body4d8->SetRotation(Eva::EmMathConst::qIdentity);
    }
}

// 0x1400e6aa0
void Mob::Func0E6AA0(MobHitEntry* entry, void* data) {
    if (entry != nullptr) {
        std::memcpy(&m_kind1d94, entry, sizeof(*entry));
        m_value1e18 = reinterpret_cast<unsigned __int64>(data);
    }
}

static const char* s_skill_ord = "ORD";  // 0x141487b90
static const char* s_skill_ckd = "CKD";  // 0x141487b98

// 0x1400c7350: reports the hits on this fighter.
void Mob::vf72(MobHitList* list) {
    int count = list->m_count18068;
    if (count > 0) {
        int layer = Func1473B0();
        for (int i = 0; i < count; ++i) {
            MobHitRecord* record = &list->m_records[i];
            if (record->m_mob40 == this && record->m_id34 == layer) {
                MobBattleObj4AB8* effects = MobGetBattleObj4AB8();
                if (effects != nullptr) {
                    effects->Func65E50(this, record);
                }
            }
        }
    }
}

// 0x1400cfab0: whether the running skill is "ORD" or "CKD".
int Mob::IsOrdOrCkdSkill() const {
    const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
    if (skill != nullptr &&
        (std::strcmp(skill, s_skill_ord) == 0 || std::strcmp(skill, s_skill_ckd) == 0)) {
        return 1;
    }
    return 0;
}

// 0x1400d4940: brings a defeated fighter back under control.
void Mob::vf60() {
    if (vf62() == 0) {
        return;
    }
    if ((m_flags78 & 4) != 0) {
        return;
    }
    m_sub1fd0.Func10F740();
    m_flags54 &= ~8u;
    m_flags78 &= ~0x10u;
    m_state4e8->Reset(1);
    m_flags78 &= ~0x301u;
    MobBattleObj4AB8* list = MobGetBattleObj4AB8();
    if (list != nullptr) {
        list->Func660C0(this);
    }
    m_sub1fd0.m_reviveSlot350 = -1;
    m_sub2328.Clear();
    if (xv2p_ProtectIsGbbMode()) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->vf45();
        }
        if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func155F70() != 0) {
            m_flags60 &= ~0x400u;
            m_stageReturning669c = 0;
            m_stageReturnTime66a0 = 0.0f;
            m_stageReturnTotal66a4 = 0.0f;
        }
    }
}

// 0x1400d4a20: another fighter fills up the stamina this one needs to come back (GUESS: name).
void Mob::Revive(Mob* helper) {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys->GetMode80() == 1 && (g_mob_quest_sys->Func80F310(m_index44) == 0 ||
                                  sys->Func156210(helper->m_index44, m_index44) == 0)) {
        Func0E5F30(0);
        return;
    }
    if (sys->Func155F80() != 0 || sys->Func156200() != 0 || sys->Func155E70() != 0 || sys->Func1564F0() != 0) {
        return;
    }
    if (xv2p_ProtectIsGbbMode() && MobQuestFlagTest(0xd) != 0 && MobQuestFunc818900(this, 0) == 1) {
        Func0E5F30(0);
        return;
    }
    if (sys->Func156360() != 0 || vf62() == 0) {
        return;
    }
    float full = GetBoostedFactor();
    float stamina = m_sub1fd0.m_stamina338;
    float missing = full - stamina;
    g_14157f958->Func7FAC50(helper->m_sub1fd0.m_event_id330, missing);
    g_mob_battle_stats->Func179560(helper->m_index44, missing);
    if (!IsRemoteKind()) {
        m_sub1fd0.m_stamina33c = stamina;
        m_sub1fd0.m_stamina338 = full;
        m_sub1fd0.m_value344 = 1;
        m_sub1fd0.m_value340 = 1;
        MobBattleObj4AB8* list = MobGetBattleObj4AB8();
        if (list != nullptr) {
            m_sub1fd0.m_reviveSlot350 = list->Func64CE0(helper);
        }
    }
}

// 0x1400d5690: gives control back and starts what the kind of fighter needs.
void Mob::vf17() {
    if ((m_flags78 & 0x40000) != 0) {
        return;
    }
    m_flags78 &= ~0x10u;
    m_state4e8->Reset(1);
    m_flags78 &= ~0x300u;
    if (m_owned4e0 != nullptr) {
        m_flags78 &= ~1u;
        m_owned4e0->Deactivate();
    }
    if (m_bad_status.m_hook1f0 != nullptr) {
        m_bad_status.m_hook1f0->vf01();
    }
    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
        m_vfx9e0.m_obj20->Func102950();
        m_vfx9e0.m_obj20->Func102810();
    }
    if (m_mode40 == 1) {
        Func0BC8D0();
    } else if (m_mode40 == 2) {
        Func0BC300(m_stats0b0.m_factor0c0);
    } else if (m_mode40 == 3) {
        Func0BADD0();
    }
    m_state4e8->Func1F63B0();
}

// 0x1400d5c90: puts the fighter into its first state, without control and without physics.
void Mob::ResetForStart(int inAir) {
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    if (inAir != 0) {
        LeaveGround();
    } else {
        SetGrounded();
    }
    if (vf62()) {
        ChangeState(0xf);
    } else {
        PlayAction(0);
        MobBodyAnim* anim = m_body4d8->vf104(-1);
        if (anim != nullptr) {
            anim->m_value7c = 1.0f;
        }
        ChangeState(0xd);
    }
    if (GetFpfValue() != 0) {
        PlayAction(0);
        ChangeState(0);
        m_sub6430.m_value138 = 0;
    }
    m_flags78 |= 0x300;
    if (m_owned4e0 != nullptr) {
        m_flags78 |= 1;
    }
    if (m_bad_status.m_hook1f0 != nullptr) {
        m_bad_status.m_hook1f0->vf01();
    }
    g_mob_vfx_system->Func963930(&m_vfx9e0, 0xffffffff, 1);
    g_mob_vfx_system2->Func79C2E0(&m_vfx9e0);
    m_vfx9e0.m_obj20->Func102800();
    m_value1cec = 0;
    m_sub1cf0.Reset();
    m_sub1d04.Reset();
    Func0E5260();
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    ResetMovement();
    MobBody* body = m_body4d8;
    for (int i = 0; i < 7; ++i) {
        m_motion1cb0[i] = 0.0f;
    }
    m_dir1cd0.Set(Eva::EmVector(0.0f, 0.0f, -1.0f, 0.0f));
    m_value1ce0 = 0.5f;
    m_value1ce4 = 0;
    m_value1ce8 = 0;
    if (body != nullptr) {
        body->SetRotation(Eva::EmMathConst::qIdentity);
    }
    m_state4e8->Func1F63B0();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A08C0();
    }
    if (m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Reset();
    }
}

// 0x1400c44b0: puts on a part set of the character's file; -1 stands for the costume.
void Mob::SetPartSet(int index, int restore) {
    m_sub1fd0.m_partSet328 = -1;
    m_sub1fd0.m_restore32c = 0;
    if (index < 0) {
        index = m_stats0b0.m_partSet08;
    }
    const MobBcsHeader* bcs = m_files4d0->m_bcs00->m_header08;
    if (bcs != nullptr && bcs->GetPartSet(index) != nullptr) {
        m_body4d8->SetPartSet(index);
        m_body4d8->vf01(0.0f, 0);
        if (index != m_stats0b0.m_partSet08) {
            m_sub1fd0.m_partSet328 = index;
            m_sub1fd0.m_restore32c = restore;
        }
    }
}

// 0x1400c8460: the animations an action takes from its file kind.
MobSequencer* Mob::GetSequencer(int kind) const {
    switch (kind) {
    case 3:
        return m_sequencer598;
    case 4:
        return m_sequencer548;
    case 5: {
        const int owner = m_sub6430.m_value1f8;
        if (owner >= 0) {
            const int borrowed = m_sub6430.m_value1fc;
            if (borrowed != -1) {
                return m_index44 == owner ? m_skillSequencers550[borrowed] : m_borrowedSequencers5b0[owner][borrowed];
            }
        }
        int slot = reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillSlot();
        if (slot != -1) {
            return m_skillSequencers550[slot];
        }
        break;
    }
    case 9:
        return m_sequencer5a0;
    case 16:
        return m_sequencer5a8;
    }
    return nullptr;
}

// 0x1400c8dc0: the status that decides how hits work on the fighter: the strongest request of this frame against the current one, or -1.
int Mob::vf77(int index) {
    const unsigned int flags5c = m_flags5c;
    const int held = m_flags5c & 1;
    const unsigned int flags60 = m_flags60;
    const unsigned int flags58 = m_flags58;
    int current = m_state1ea4;
    int wanted = -1;
    wanted = (flags60 & 4) != 0 ? 0x17 : wanted;
    if ((flags58 & 0x800000) != 0 && !IsGuarded()) {
        wanted = 5;
    }
    if ((flags5c & 0x800000) != 0 && !IsGuarded()) {
        wanted = 0x15;
    }
    if ((flags5c & 0x1000000) != 0) {
        wanted = 0x16;
    }
    if ((flags60 & 0x100) != 0) {
        wanted = 0x18;
    }
    if ((flags58 & 0x10000000) != 0) {
        wanted = 0xf;
    }
    if (held) {
        wanted = 0x10;
    }
    if ((flags58 & 0x200000) != 0) {
        wanted = 2;
    }
    if ((flags5c & 0x100000) != 0) {
        wanted = 0x14;
    }
    if ((flags58 & 0x400000) != 0) {
        wanted = 3;
    }
    if ((flags5c & 0x10000) != 0) {
        wanted = 0x13;
    }
    if ((flags5c & 0x400) != 0) {
        wanted = 0x11;
    }
    if ((flags5c & 0x800) != 0) {
        wanted = 0x12;
    }
    if (IsGuarded() && (wanted == 5 || current == 5 || wanted == 0x15 || current == 0x15)) {
        return -1;
    }
    if (wanted != -1) {
        switch (wanted) {
        case 5:
            if (current == 2 || current == 0x14) {
                break;
            }
        case 0x15:
            if (current == 2 || current == 0x14) {
                break;
            }
        case 0xf:
            if (current == 3 || current == 0x13) {
                break;
            }
        case 0x19:
            if (current == 3 || current == 0x13) {
                break;
            }
        case 0x10:
            if (current == 3 || current == 0x13) {
                break;
            }
            if (wanted == 0x10 && current == 0x19) {
                break;
            }
        case 2:
        case 0x14:
        case 0x16:
        case 0x18:
            if (current == 3 || current == 0x13 || current == 8) {
                break;
            }
        case 3:
        case 0x13:
            if (current == 0) {
                break;
            }
            current = wanted;
            break;
        case 0x11:
        case 0x12:
            if (current == 0) {
                break;
            }
            if (HasBreak() && (current == 2 || current == 3 || current == 0x14)) {
                current = wanted;
                break;
            }
            if (current == 0x13) {
                break;
            }
            if ((current == 3 || current == 0x13 || current == 5 || current == 0x15) && current != 0x13) {
                current = 0x13;
            } else {
                current = wanted;
            }
            break;
        case 0x17:
            if (current == -1) {
                current = wanted;
            }
            break;
        }
    }
    return current;
}

// 0x1400cf810: whether another machine runs the fighter this one aims at.
int Mob::IsTargetElsewhere() {
    if ((m_flags70 & 0x80) == 0) {
        return 0;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    int inEvent = 0;
    if (sys != nullptr && sys->IsGbbMode() == 1 && g_mob_quest_sys != nullptr) {
        // Called on the quest system, whose +0xa00 object has the state asked for.
        inEvent = reinterpret_cast<Mob*>(g_mob_quest_sys)->IsVfxState4Or5();
    }
    if (inEvent == 0) {
        m_flags70 &= ~0x80u;
    }
    if (sys != nullptr && sys->IsGbbMode() == 1) {
        int count = MobQuestFunc816010();
        for (int i = 0; i < count; ++i) {
            if (g_mob_quest_sys->m_obj930->Func806460(i) == 1) {
                return 0;
            }
        }
    }
    if (inEvent == 1) {
        m_flags70 &= ~0x80u;
    }
    switch (GetControlKind()) {
    case 1:
    case 3:
        break;
    default:
        return 0;
    }
    if (IsRemoteKind() || static_cast<unsigned int>(m_sub1fd0.m_target_mode164) > 1) {
        return 0;
    }
    Mob* target = m_sub1fd0.m_target050;
    if (target == nullptr) {
        return 0;
    }
    switch (target->GetControlKind()) {
    case 0:
    case 2:
        break;
    default:
        return 0;
    }
    if (m_slot27cc == target->m_index44 || target->m_index44 == g_mob_network->m_session50) {
        return 0;
    }
    return 1;
}

// 0x1400cf940: whether the session that runs the fighter is gone; remembers which ones are.
int Mob::IsOwnerLost() {
    if (IsRemoteKind() && (m_flags78 & 0x40000) == 0 && GetControlKind() != 2) {
        int slot = m_slot27cc;
        if (slot >= 0) {
            const int bit = 1 << slot;
            if (slot >= 14 || (m_lostSessions280c & bit) == 0) {
                int lost = g_mob_network->Func1FD9C0(slot);
                if (lost == 1 && static_cast<unsigned int>(slot) <= 13) {
                    m_lostSessions280c |= bit;
                }
                return lost;
            }
        }
    }
    return 0;
}

// 0x1400cfdc0: whether the camera of this screen shows the fighter, its target or the one that holds it.
int Mob::IsOnScreen() {
    MobModeGate* gate = g_mob_mode_gate;
    if (gate == nullptr) {
        return 0;
    }
    if (gate->Func0B9400() == 0) {
        return 1;
    }
    Common::GameRenderPass* render_pass = Common::GameRenderPass::GetInstancePtr();
    if (render_pass == nullptr) {
        return 0;
    }
    Mob* mob = gate->GetScreenMob(render_pass->GetDevidedScreenIndex());
    if (mob == nullptr) {
        return 0;
    }
    if (mob == this) {
        return 1;
    }
    Mob* target = mob->m_sub1fd0.GetTarget();
    if (target != this) {
        return 0;
    }
    MobSubB10* sub = &mob->m_sub_b10;
    if (sub == nullptr) {
        return 0;
    }
    Mob* other = sub->Func107470();
    if (other == nullptr) {
        return 0;
    }
    if (other->Func0C8770() != 0x1875) {
        return 0;
    }
    return 1;
}

// 0x1400d0430: 0 while the ultimate skill "BCG" is not allowed.
int Mob::CanUseUltSlot(int slot) {
    if (slot == 4 || slot == 5) {
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[slot].m_data00;
        if (skill != nullptr && std::strcmp(skill->m_code00, "BCG") == 0) {
            if (xv2p_ProtectIsGbbMode() && !MobQuestFunc8176F0()) {
                return 0;
            }
            if (m_stats0b0.HasPartner() != 0) {
                return 0;
            }
            if (g_mob_battle_sys->Func156190() != 0 && g_mob_battle_sys->m_objd548 != nullptr &&
                g_mob_battle_sys->m_objd548->m_valuef8 != 0) {
                return 0;
            }
        }
    }
    return 1;
}

// 0x1400d0990: 0 while the skill of the slot is a transformation that is not allowed.
int Mob::CanTransform(int slot) {
    if (static_cast<unsigned int>(slot) <= 8) {
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[slot].m_data00;
        if (skill != nullptr && skill->m_kind36 >= 9 && skill->m_kind36 <= 13) {
            if (!MobQuestFunc817830()) {
                return 0;
            }
            if (xv2p_ProtectIsGbbMode() && (MobQuestFlagTest(12) || MobQuestFlagTest(13)) &&
                !MobQuestFunc818900(this, 0)) {
                return 0;
            }
        }
    }
    return 1;
}

// 0x1400d1930: turns and pitches towards a point.
void Mob::TurnToPoint(const MobVec4* point, int apply) {
    Eva::EmVector dir;
    dir.v = _mm_sub_ps(_mm_loadu_ps(point->m), m_pos1a70.v);
    float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length != 0.0f) {
        dir.v = _mm_mul_ps(dir.v, _mm_set1_ps(1.0f / length));
    }
    if (g_mob_battle_sys->Func155E40() != 0 || !IsReplayed()) {
        ApplyDir(&dir, apply);
    }
    float pitch;
    MobDirToAngles(&dir, nullptr, &pitch, nullptr);
    SetPitch(-pitch, apply);
}

// 0x1400d1a10
void Mob::StartFace(int kind, int arg2, int arg3, int frames, int fade, float arg6, float arg7, int flags) {
    m_sub63f0.m_active00 = 1;
    m_sub63f0.m_value04 = kind;
    m_sub63f0.m_value08 = arg2;
    m_sub63f0.m_value0c = arg3;
    m_sub63f0.m_value10 = arg6;
    m_sub63f0.m_value14 = arg7;
    m_sub63f0.m_time18 = static_cast<float>(frames);
    m_sub63f0.m_total1c = static_cast<float>(frames);
    m_sub63f0.m_fade20 = static_cast<float>(fade);
    m_sub63f0.m_value24 = 0;
    m_sub63f0.m_flags28 = flags;
}

// 0x1400d51a0: gives back what LoadSkill loaded for the nine slots.
void Mob::ReleaseSkills() {
    for (int i = 0; i < 9; ++i) {
        if (m_files4d0 != nullptr) {
            m_files4d0->Func114CA0(i + 12);
            m_files4d0->Func114C90(i + 5);
            m_files4d0->Func114CC0(i + 1);
            m_files4d0->Func114CD0(i + 1);
            m_files4d0->Func114CB0(i + 4);
        }
        m_sub11d0.m_sets50[i] = nullptr;
        m_state4e8->m_commandsd58[i] = nullptr;
        if (m_skillSequencers550[i] != nullptr) {
            delete m_skillSequencers550[i];
            m_skillSequencers550[i] = nullptr;
        }
        MobStatsB0::Skill& skill = const_cast<MobStatsB0::Skill&>(m_stats0b0.GetSkills()[i]);
        m_obj9d8->Func117050(i, skill.m_data00);
        skill = MobStatsB0::Skill();
    }
}

// 0x1400d52b0: gives back the animations taken from the skills of the other fighters.
void Mob::ReleaseBorrowed() {
    MobBattleSys* sys = g_mob_battle_sys;
    for (int i = 0; i < 14; ++i) {
        for (int slot = 0; slot < 9; ++slot) {
            if (m_borrowedSequencers5b0[i][slot] != nullptr) {
                delete m_borrowedSequencers5b0[i][slot];
                m_borrowedSequencers5b0[i][slot] = nullptr;
            }
        }
        for (int side = 0; side < 2; ++side) {
            sys->Func158080(m_index44, side, i, 0);
        }
    }
}

// 0x1400d8550: remembers the command that a skill replaces.
int Mob::SetSkillOverride(const BcmEntry* skill, const MobOverrideSource* source) {
    m_sub6430.m_value168 = 0;
    m_sub6430.m_overridden16c = 0;
    std::memset(m_sub6430.m_override170, 0, sizeof(m_sub6430.m_override170));
    m_sub6430.m_value1e8 = 0;
    m_sub6430.m_value1f0 = 0;
    m_sub6430.m_overrideSlot1e0 = -1;
    m_sub6430.m_value1e4 = -1;
    m_sub6430.m_value1ec = -1;
    int known = source->m_kind6c == 0xb || source->m_kind6c == 0xc;
    if (source->m_entry10 != nullptr && source->m_flags00 < 0 && known) {
        m_sub6430.m_value168 = source->m_kind6c;
        int slot = (static_cast<unsigned int>(source->m_flags00) >> 8) & 0xf;
        if (slot != 0 && static_cast<unsigned int>(slot - 1) <= 8) {
            m_sub6430.m_overridden16c = 1;
            reinterpret_cast<BcmEntry&>(m_sub6430.m_override170) = *skill;
            m_sub6430.m_overrideSlot1e0 = slot - 1;
            m_sub6430.m_value1e4 = MobBcmEntryIndex(source->m_file08, source->m_entry10);
            const MobStatsB0::SkillData* data = m_stats0b0.GetSkills()[slot - 1].m_data00;
            if (data != nullptr) {
                m_sub6430.m_value1e8 = MobBcmEntryStat(source->m_data20);
                m_sub6430.m_value1f0 = reinterpret_cast<unsigned __int64>(data);
                m_sub6430.m_value1ec = static_cast<short>(data->m_kind36);
            }
        }
        return 1;
    }
    return 0;
}

// 0x1400d8820
void Mob::LoadSkill(int slot, int id) {
    m_sub11d0.m_sets50[slot] = m_files4d0->Func113D40(slot + 5);
    MobState4E8* state = m_state4e8;
    state->m_commandsd58[slot] = m_files4d0->Func113D80(slot + 1);
    void* file = m_files4d0->Func113D90(slot + 2);
    if (static_cast<unsigned int>(slot) <= 8) {
        m_skillFiles500[slot] = file;
    }
    const Eva::EAN_HEADER* animations = m_files4d0->Func113D60(slot + 4);
    if (animations != nullptr) {
        if (m_skillSequencers550[slot] != nullptr) {
            delete m_skillSequencers550[slot];
            m_skillSequencers550[slot] = nullptr;
        }
        m_skillSequencers550[slot] = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
    }
    MobStatsB0::SkillData* data = MobFindSkillData(slot, id);
    MobStatsB0::Skill* skills = const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills());
    skills[slot].m_data00 = data;
    if (data != nullptr) {
        m_stats0b0.SetSkillRate(slot, static_cast<float>(data->m_percent10) * 0.01f);
    }
}

// 0x1400d8d60: remembers which skill of the attacker hit, or none.
void Mob::SetHitSkill(const Mob* attacker, int slot) {
    if (attacker != nullptr && static_cast<unsigned int>(slot) <= 8 &&
        attacker->m_stats0b0.GetSkills()[slot].m_data00 != nullptr) {
        m_value1f10 = s_skill_types[slot];
        m_value1f14 = static_cast<short>(attacker->m_stats0b0.GetSkills()[slot].m_data00->m_id08);
        m_value1f18 = attacker->m_sub11d0.m_bacId0b8;
        if (xv2p_ProtectIsGbbMode()) {
            MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
            if (cast != nullptr) {
                cast->Set414(m_value1f10, m_value1f14);
            }
        }
    } else {
        if (xv2p_ProtectIsGbbMode()) {
            MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
            if (cast != nullptr) {
                cast->m_value41c = -1;
                cast->m_value420 = -1;
            }
        }
        m_value1f10 = -1;
        m_value1f14 = -1;
        m_value1f18 = -1;
    }
}

// 0x1400d9130: ends the effect that some of the transformations keep running.
void Mob::StopFormEffect() {
    if ((m_stats0b0.m_flags00 & 1) == 0 || m_sub1fd0.m_kind31c < 0) {
        return;
    }
    int id;
    if (m_sub1fd0.m_kind31c > 2) {
        if (m_sub1fd0.m_kind31c != 10) {
            return;
        }
        id = 0x396;
    } else {
        id = 0x395;
    }
    MobVfxParam param;
    param.m_effectId00 = id;
    param.m_owner08 = &m_vfx9e0;
    g_mob_vfx_system->Play(&param, 0, -1, 1, -1, -1);
    if (m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
}

// 0x1400da010: ends status 0x17.
void Mob::StopReflect(int keepShots) {
    if ((m_flags60 & 4) != 0 && keepShots == 0) {
        g_mob_link_system->Release(m_sub6430.m_id218, m_sub6430.m_id21c, this, m_sub6430.m_value220, 0.0f);
    }
    m_sub6430.m_id218 = -1;
    m_sub6430.m_id21c = -1;
    m_sub6430.m_value220 = 0.0f;
    m_flags60 &= ~4u;
    m_sub6430.m_value224 = 0;
    m_sub6430.m_super228 = 0;
    m_sub6430.m_ultimate22c = 0;
}

// 0x1400da090: starts status 0x17.
void Mob::StartReflect(int id, int id2, float scale, short level, int super, int ultimate, int awoken, int arg8) {
    if ((m_flags60 & 4) != 0) {
        g_mob_link_system->Release(m_sub6430.m_id218, m_sub6430.m_id21c, this, m_sub6430.m_value220, 0.0f);
        m_flags60 &= ~4u;
    }
    m_sub6430.m_id218 = id;
    m_sub6430.m_id21c = id2;
    m_sub6430.m_value220 = scale;
    m_sub6430.m_value224 = level;
    m_sub6430.m_super228 = super;
    m_sub6430.m_ultimate22c = ultimate;
    m_sub6430.m_awoken230 = awoken;
    m_sub6430.m_value234 = arg8;
    m_flags60 |= 4;
}

// 0x1400d3a80: moves the fighter to where the physics body went and hands the position to the model.
void Mob::vf40() {
    if (m_owned4e0 != nullptr) {
        m_sub6430.m_checked0d0 = 0;
        m_sub6430.m_altCancel0d4 = MobCheckAltCancel(this);
        m_sub6430.m_checked0d0 = 1;
        m_owned4e0->vf07();
        if ((static_cast<unsigned int>(GetControlKind()) <= 1 || m_sub11d0.m_state3f0 != 0x34) && m_value1cec == 0) {
            void* body = m_owned4e0->GetBody();
            if (body != nullptr) {
                Eva::EmVector speed;
                speed.v = _mm_loadu_ps(&m_vec1ad0.x);
                Eva::EmVector from = m_snapshot400.m_pos00;
                Eva::EmVector to = from + Eva::EmMathConst::vY * speed;
                if (speed.y < 0.0f && MobBodyCastRay(body, &from, &to, 0x1f, nullptr, nullptr, nullptr)) {
                    m_value1cec = 1;
                }
            }
        }
        if (!IsPhysicsOff()) {
            m_vec1ac0 = m_pos1a70;
            m_pos1a70 = m_owned4e0->GetPos();
            m_pos1a70.w = 1.0f;
            if (m_sub11d0.m_bacId0b8 == 0x52e && MobQuestFunc816B70() == 0xe) {
                m_pos1a70 = Eva::EmVector(-5.08468f, 10.023811f, 5.31054f, 1.0f);
                m_pos1a70.w = 1.0f;
            }
            Eva::EmVector moved = m_pos1a70 - m_vec1ac0;
            m_vec1ac0 = moved - GetRootMotion();
            UpdateBodyOffset();
            m_vec1b00 = (reinterpret_cast<const Eva::EmVector&>(m_owned4e0->m_upc0) - m_vec1b00) * Eva::EmVector(0.25f, 0.25f, 0.25f, 0.25f) + m_vec1b00;
        } else {
            m_vec1ac0 = Eva::EmMathConst::vZero;
            if (!vf65()) {
                MobBodyAnim* anim = m_body4d8->vf104(-1);
                if (anim != nullptr && (anim->m_flags48 & 7) != 0) {
                    m_pos1a70 = m_pos1a70 + GetRootMotion();
                }
                Eva::EmVector pos = m_pos1a70;
                m_owned4e0->SetPos(pos);
            }
        }
    } else {
        MobBodyAnim* anim = m_body4d8->vf104(-1);
        if (anim != nullptr && (anim->m_flags48 & 7) != 0) {
            m_pos1a70 = GetRootMotion() + m_pos1a70;
        }
    }
    {
        Eva::EmVector pos = m_pos1a70 - m_bodyOffset1b10;
        m_body4d8->vf59(&pos);
    }
    Func0E0B80();
}

// 0x1400d6cb0: puts the fighter into a neutral state, on the ground or in the air.
void Mob::ResetForDemo(int inAir) {
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    if (inAir) {
        LeaveGround();
    } else {
        SetGrounded();
    }
    if (vf62()) {
        ChangeState(0xf);
    } else {
        PlayAction(0);
        MobBodyAnim* anim = m_body4d8->vf104(-1);
        if (anim != nullptr) {
            anim->m_value7c = 1.0f;
        }
        ChangeState(0xd);
    }
    m_flags78 &= ~0x300u;
    if (m_owned4e0 != nullptr) {
        m_flags78 &= ~1u;
    }
    if (m_bad_status.m_hook1f0 != nullptr) {
        m_bad_status.m_hook1f0->vf01();
    }
    g_mob_vfx_system->Func963930(&m_vfx9e0, 0xffffffff, 1);
    g_mob_vfx_system2->Func79C2E0(&m_vfx9e0);
    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
        m_vfx9e0.m_obj20->Func102950();
        m_vfx9e0.m_obj20->Func102810();
    }
    m_value1cec = 0;
    m_sub1cf0.Reset();
    m_sub1d04.Reset();
    Func0E5260();
    m_sub1fd0.Func10F740();
    m_flags64 &= ~3u;
    m_sub1fd0.m_id2f0 = -1;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    ResetMovement();
    MobBody* body = m_body4d8;
    for (int i = 0; i < 7; ++i) {
        m_motion1cb0[i] = 0.0f;
    }
    m_dir1cd0.Set(Eva::EmVector(0.0f, 0.0f, -1.0f, 0.0f));
    m_value1ce0 = 0.5f;
    m_value1ce4 = 0;
    m_value1ce8 = 0;
    if (body != nullptr) {
        body->SetRotation(Eva::EmMathConst::qIdentity);
    }
    m_state4e8->Func1F63B0();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A08C0();
    }
    if (m_bad_status.m_obj1f8 != nullptr) {
        m_bad_status.m_obj1f8->Func11CCB0();
    }
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Reset();
    }
}

// 0x1400d7130: remembers where a hit that throws the fighter to another part of the stage begins and ends.
void Mob::StartStageMove(const float* height) {
    m_value1b90 = 0;
    m_vec1ba0 = Eva::EmMathConst::vW;
    m_vec1bb0 = Eva::EmMathConst::vW;
    m_value1bc0 = 0.0f;
    m_value1bc4 = 0;
    m_vec1bd0 = Eva::EmMathConst::vW;
    m_value1be0 = 0;
    SetFloat(&m_value1b90, *height);
    MobBattleSys* sys = g_mob_battle_sys;
    Eva::EmVector pos;
    pos.v = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
    Eva::EmVector dir;
    dir.v = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
    if (sys != nullptr) {
        MobStageGates* gates = sys->GetStageGates();
        if (gates != nullptr) {
            int index = gates->Find(this, 1);
            MobStageMarkers* markers = sys->GetStageMarkers();
            if (markers != nullptr) {
                const MobStageMarker* marker = markers->GetMarker(index);
                if (marker != nullptr && MobGetStagePoint(marker->m_name28.c_str(), markers, &pos, &dir)) {
                    m_vec1bb0 = pos;
                }
            }
        }
    }
    reinterpret_cast<int&>(m_value1bc0) = m_value1b90;
    Eva::EmVector center = GetPosInline();
    center.y += m_stats0b0.m_centerHeight24c;
    m_value1be0 = reinterpret_cast<unsigned __int64>(m_link1e20[0]);
    m_vec1ba0 = center;
}

// 0x1400ddd00: keeps the positions and the state of this frame, for the next one to compare with.
void Mob::vf55() {
    Mob* target = m_sub1fd0.GetTarget();
    void* lock = m_sub1fd0.Func10F260();
    m_snapshot400.m_previous10 = m_snapshot400.m_pos00;
    m_snapshot400.m_pos00 = m_pos1a70;
    m_snapshot400.m_body20 = GetPosInline();
    Eva::EmVector center = GetPosInline();
    center.y += m_stats0b0.m_centerHeight24c;
    m_snapshot400.m_center30 = center;
    if (target != nullptr) {
        m_snapshot400.m_target40 = m_sub1fd0.Func10E900();
        m_snapshot400.m_target40.w = 1.0f;
        m_snapshot400.m_targetCenter50 = m_sub1fd0.Func10EA70();
        m_snapshot400.m_targetCenter50.w = 1.0f;
    } else if (lock != nullptr) {
        m_snapshot400.m_target40 = m_sub1fd0.Func10E870();
        m_snapshot400.m_target40.w = 1.0f;
        m_snapshot400.m_targetCenter50 = m_sub1fd0.Func10E870();
        m_snapshot400.m_targetCenter50.w = 1.0f;
    } else {
        m_snapshot400.m_target40 = Eva::EmMathConst::vZero;
        m_snapshot400.m_targetCenter50 = Eva::EmMathConst::vZero;
    }
    m_snapshot400.m_dir60 = Forward();
    SetRotationFromAngles(&m_snapshot400.m_rotation70, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
    m_snapshot400.m_flagsb0 = m_flags54;
    m_snapshot400.m_bacIdb4 = m_sub11d0.m_bacId0b8;
    m_snapshot400.m_stateb8 = m_sub11d0.m_state3f0;
    m_snapshot400.m_targetIndexbc = target != nullptr ? target->m_index44 : -1;
    int time = m_sub11d0.m_value0d0;
    m_snapshot400.m_framec0 = static_cast<float>(time & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(time >> 16);
    m_snapshot400.m_idlec4 = 0;
    if ((m_flags58 & 2) == 0) {
        switch (m_sub1fd0.m_kind31c) {
        case 0xb:
        case 0xc:
            break;
        default:
            switch (m_sub11d0.m_state3f0) {
            case 1:
            case 2:
            case 0xd:
                m_snapshot400.m_idlec4 = 1;
            }
        }
    }
}

// 0x1400df0c0
void Mob::UseKi(float amount, int report) {
    if (amount < 0.0f || IsRemoteKind() || (m_flags58 & 0x20000) != 0) {
        return;
    }
    m_stats0b0.m_ki05c -= amount;
    if (m_stats0b0.m_ki05c < 0.0f) {
        m_stats0b0.m_ki05c = 0.0f;
        if (m_state4e8 != nullptr) {
            m_state4e8->vf33(m_sub11d0.m_value114, m_sub11d0.m_value118);
        }
    }
    if (report != 0) {
        MobBattleObj4AB8* obj = MobGetBattleObj4AB8();
        if (obj != nullptr) {
            obj->Func664C0(this, amount);
        }
    }
}

// 0x1400dffe0: smooths the distance between the physics body and the model on slopes and steps.
void Mob::UpdateBodyOffset() {
    if (m_owned4e0->m_slidinge8 == 0 && MobAbs(m_vec1ac0.y) > 0.05f && static_cast<unsigned int>(m_mode40 - 1) > 1) {
        m_bodyOffset1b10.y += m_vec1ac0.y;
        m_bodyOffset1b10.y = m_owned4e0->m_stepe4 * 0.4f + m_bodyOffset1b10.y * 0.6f;
    } else {
        m_bodyOffset1b10.y = m_owned4e0->m_stepe4 * 0.4f + m_bodyOffset1b10.y * 0.6f;
    }
    if (IsRemoteKind()) {
        m_bodyOffset1b10.y = 0.0f;
    }
    float offset = m_bodyOffset1b10.y;
    if (GetPosInline().y - GroundHeight() < 0.005f) {
        m_bodyOffset1b10.y = 0.0f;
        offset = GetPosInline().y - GroundHeight();
    }
    m_bodyOffset1b10.y = offset;
    if (m_vec1ad0.y < 0.0f) {
        m_bodyOffset1b10.y = 0.0f;
        float y = GetPosInline().y;
        if (y - offset < GroundHeight() + 0.01f) {
            m_bodyOffset1b10.y = m_owned4e0->m_stepe4;
        } else {
            m_bodyOffset1b10.y = 0.0f;
        }
    }
    if (m_owned4e0->m_slidinge8 == 0) {
        int blocked = 0;
        if (m_owned4e0->m_wallec != 0 && LengthSquared(m_vec1ac0) > 0.001f) {
            Eva::EmVector wanted = m_vec1ad0;
            float length = std::sqrt(LengthSquared(wanted));
            if (length != 0.0f) {
                wanted.v = _mm_mul_ps(wanted.v, _mm_set1_ps(1.0f / length));
            }
            Eva::EmVector moved = m_vec1ac0;
            length = std::sqrt(LengthSquared(moved));
            if (length != 0.0f) {
                moved.v = _mm_mul_ps(moved.v, _mm_set1_ps(1.0f / length));
            }
            if (moved.x * wanted.x + moved.y * wanted.y + moved.z * wanted.z < -0.9f) {
                blocked = 1;
            }
        }
        if (LengthSquared(m_vec1b60) > 0.01f) {
            blocked = 1;
        }
        float x = m_vec1ac0.x;
        float z = m_vec1ac0.z;
        if (blocked) {
            x *= 0.25f;
            z *= 0.25f;
        }
        m_bodyOffset1b10.x = (m_bodyOffset1b10.x + x) * 0.6f;
        m_bodyOffset1b10.z = (m_bodyOffset1b10.z + z) * 0.6f;
    } else {
        m_bodyOffset1b10.x *= 0.4f;
        m_bodyOffset1b10.z *= 0.4f;
    }
}

// 0x1400e0980: a fixed hit reaction, 0x1f, with some values of the hit that came.
int Mob::StartGuardedHit(unsigned __int64 source, const MobHitEntry* entry) {
    MobHitEntry hit;
    if (entry != nullptr) {
        std::memcpy(&hit, entry, sizeof(hit));
    }
    const MobHitEntry* fixed = MobGetGuardedHit();
    if (fixed != nullptr) {
        LastHit() = *fixed;
    }
    m_value1e18 = source;
    if (entry != nullptr) {
        LastHit().m_value10 = hit.m_value10;
        LastHit().m_value12 = hit.m_value12;
        LastHit().m_value14 = hit.m_value14;
        LastHit().m_value18 = hit.m_value18;
        LastHit().m_value1a = hit.m_value1a;
        LastHit().m_value1c = hit.m_value1c;
        LastHit().m_value20 = hit.m_value20;
        LastHit().m_value22 = hit.m_value22;
        LastHit().m_value24 = hit.m_value24;
        LastHit().m_value6c = hit.m_value6c;
        LastHit().m_value6e = hit.m_value6e;
        LastHit().m_value0c = hit.m_value0c;
        LastHit().m_value0e = hit.m_value0e;
    }
    float extra = 0.0f;
    if (IsRemoteKind() && LastHit().m_remoteTime32 > 0) {
        extra = static_cast<float>(LastHit().m_remoteTime32) + 1.0f;
    }
    float time;
    if (LastHit().m_invincible50 >= 0) {
        time = static_cast<float>(LastHit().m_invincible50);
    } else {
        time = 10.0f;
    }
    m_invincibleTime1e98 = time + extra;
    return 0x1f;
}

// 0x1400e5260: forgets who defeated whom.
void Mob::Func0E5260() {
    for (unsigned int i = 0; i < 14; ++i) {
        m_knockOutBy1f48[i] = -1;
    }
    for (unsigned int i = 0; i < 14; ++i) {
        m_knockedOut1f80[i] = 0;
    }
}

// 0x1400e6b10: the bad statuses that the last hit causes.
void Mob::ApplyHitStatus() {
    if (static_cast<unsigned int>(m_mode40 - 1) <= 2) {
        return;
    }
    MobHitEntry& hit = LastHit();
    unsigned int status = hit.m_status54;
    if ((status & 1) != 0) {
        if ((m_flags68 & 1) != 0) {
            m_bad_status.Func1047A0(0);
            status = hit.m_status54;
        }
        if ((m_immune6c & 1) == 0) {
            m_flags68 |= 1;
        }
    }
    if ((status & 0x10000) != 0) {
        if ((m_flags68 & 2) != 0) {
            m_bad_status.Func1047A0(1);
            status = hit.m_status54;
        }
        if ((m_immune6c & 2) == 0) {
            m_flags68 |= 2;
        }
    }
    if ((status & 0x20000) != 0) {
        if ((m_flags68 & 4) != 0) {
            m_bad_status.Func1047A0(2);
            status = hit.m_status54;
        }
        if ((m_immune6c & 4) == 0) {
            m_flags68 |= 4;
        }
    }
    if ((status & 0x40000) != 0) {
        if ((m_flags68 & 8) != 0) {
            m_bad_status.Func1047A0(3);
            status = hit.m_status54;
        }
        if ((m_immune6c & 8) == 0) {
            m_flags68 |= 8;
        }
    }
    if ((status & 0x80000) != 0) {
        if ((m_flags68 & 0x10) != 0) {
            m_bad_status.Func1047A0(4);
            status = hit.m_status54;
        }
        if ((m_immune6c & 0x10) == 0) {
            m_flags68 |= 0x10;
        }
    }
    if ((status & 0x100000) != 0) {
        if ((m_flags68 & 0x20) != 0) {
            m_bad_status.Func1047A0(5);
        }
        if ((m_immune6c & 0x20) == 0) {
            m_flags68 |= 0x20;
            int time = static_cast<int>(hit.m_statusTime5c * 65536.0f);
            m_bad_status.Func1049A0(5, &time);
        }
    }
}

// 0x1400e6c70: the hit can ask for its own time, and for more when another machine runs the fighter.
void Mob::SetInvincibleTime(float time) {
    float value = time;
    float extra = 0.0f;
    if (IsRemoteKind() && LastHit().m_remoteTime32 > 0) {
        extra = static_cast<float>(LastHit().m_remoteTime32) + 1.0f;
    }
    if (LastHit().m_invincible50 >= 0) {
        value = static_cast<float>(LastHit().m_invincible50);
    }
    m_invincibleTime1e98 = value + extra;
}

// 0x1400e6cf0: both fighters aim at each other and enter state 0x41.
void Mob::StartClash(Mob* other) {
    if (other == nullptr) {
        return;
    }
    Aim(other);
    other->Aim(this);
    m_clashIndex2714 = other->m_index44;
    ChangeState(0x41);
    other->m_clashIndex2714 = m_index44;
    other->ChangeState(0x41);
}

// 0x1400e8470: enters the state that action 0xcc held back, and tests if the way to the target is free.
void Mob::UpdateDelayedState() {
    m_value2878 = 0;
    Eva::EmVector pos = Eva::EmMathConst::vZero;
    if (static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1) {
        Mob* target = m_sub1fd0.m_target050;
        if (target != nullptr) {
            if (static_cast<unsigned int>(target->GetControlKind()) <= 1 || target->m_value2838 != 0) {
                pos = target->GetPosInline();
                pos.y += target->m_stats0b0.m_centerHeight24c;
            } else {
                HalfToVector(&pos, target->m_halfPos2748);
            }
        }
    }
    MobPointSource* source = m_sub1fd0.Func10F420();
    if (source != nullptr) {
        pos = *source->vf11();
    }
    const MobLockOnTarget* lock = static_cast<const MobLockOnTarget*>(m_sub1fd0.Func10F260());
    if (lock != nullptr) {
        pos = lock->m_posd0;
    }
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    if (pos.x != zero.x || pos.y != zero.y || pos.z != zero.z || pos.w != zero.w) {
        Eva::EmVector center = GetPosInline();
        center.y += m_stats0b0.m_centerHeight24c;
        Eva::EmVector way = pos - center;
        if (MobIsWayFree(this, &way, 0) == 1) {
            m_value2878 = 1;
        }
    }
    m_flags5c &= ~4u;
    if (!IsRemoteKind()) {
        if (m_sub11d0.m_bacId0b8 == 0xcc) {
            if (reinterpret_cast<MobAction&>(m_sub11d0).IsCurrentAnimFinished()) {
                int state = 0;
                if ((m_flags54 & 4) != 0) {
                    state = m_forcedState287c;
                }
                m_value2880 = 0;
                m_value2878 = 0;
                if (state != 0) {
                    if (state != 0x12 && state != 0x50) {
                        state = 1;
                    }
                    ChangeState(state);
                }
                m_forcedState287c = -1;
            }
        } else if (m_value2880 != 0) {
            m_value2878 = 0;
            m_value2880 = 0;
            m_value2884 = 0;
            m_forcedState287c = -1;
        }
    }
}

// 0x1400d2fa0: plays effects 0x456 to 0x45b on the fighter and the camera effect 10.
void Mob::PlayEntranceEffects() {
    PlayEffect(0, 0x45b, 0);
    PlayEffect(0, 0x456, 1);
    PlayEffect(0, 0x457, 1);
    PlayEffect(0, 0x458, 1);
    PlayEffect(0, 0x459, 1);
    PlayEffect(0, 0x45a, 1);
    MobVfxSystem2* cameraEffects = g_mob_vfx_system2;
    MobCameraEffectParam param;
    param.m_owner08 = &m_vfx9e0;
    param.m_screen38 = 0;
    param.m_value3c = -1;
    param.m_id00 = 10;
    param.m_value10 = 1;
    param.m_pos20 = Eva::EmMathConst::vZero;
    param.m_value30 = 0;
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func155F80() != 0) {
        unsigned int screens = 1;
        Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
        if (pass != nullptr) {
            Common::GameRenderPassStateMgr* state = pass->GetGRPStateMgr();
            if (state != nullptr) {
                screens = state->GetRenderingScreenNum();
            }
        }
        param.m_screen38 = static_cast<unsigned int>(m_index44) % screens;
    }
    cameraEffects->Play(&param);
}

// 0x1400d4c50: gives the volumes of the fighter's body to the hit system.
void Mob::vf68(Hit* hit) {
    if (IsInvincible() || m_owned4e0 == nullptr) {
        return;
    }
    int layer;
    if (m_sub11d0.m_state3f0 == 0x30) {
        layer = Hit::GetShotDefendLayer(this);
    } else if (m_sub11d0.m_state3f0 == 0x51) {
        layer = Hit::GetAuxLayer34_35(this);
    } else {
        layer = Hit::GetShotAttackLayer(this);
    }
    if (m_sub1d04.m_value1c != layer) {
        m_sub1d04.m_value1c = layer;
        m_sub1d28.Clear();
    }
    int count = 0;
    MobVolumeIds ids = {this, &count, &layer};
    MobBodyVolumes volumes = {&ids, &hit};
    switch (m_owned4e0->vf01()) {
    case 1: {
        void* world = g_mob_physics != nullptr ? GetPhysWorld() : nullptr;
        if (world != nullptr) {
            PhysVarChar* physics = m_owned4e0;
            if (physics != nullptr) {
                const PhysVarChar::Shapes* shapes = physics->GetShapes();
                for (unsigned int i = 0; i < static_cast<unsigned int>(static_cast<int>(physics->BodyIds().size())); ++i) {
                    unsigned int id = physics->BodyIds().at(i);
                    volumes.Add(world, &id, shapes->m_entries00[i].m_priority50);
                }
            }
        }
        break;
    }
    case 2: {
        void* world = g_mob_physics != nullptr ? GetPhysWorld() : nullptr;
        if (world != nullptr) {
            PhysVarChar* physics = m_owned4e0;
            if (physics != nullptr) {
                std::vector<unsigned int> bodies;
                physics->GetBodyIds(&bodies);
                int priority = 0;
                for (unsigned int id : bodies) {
                    volumes.Add(world, &id, priority++);
                }
            }
        }
        break;
    }
    }
    const MobBodySphere* spheres = reinterpret_cast<const MobBodySphere*>(m_stats0b0.m_unknown258 + 0x08);
    for (__int64 i = 0; i < 3; ++i) {
        const MobBodySphere& sphere = spheres[i];
        if (sphere.m_bone00 == -1) {
            continue;
        }
        Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
        m_body4d8->vf72(matrix, sphere.m_bone00);
        HitAttackVolume volume;
        ids.Fill(&volume);
        volume.m_shape00.m_type00 = 0;
        Eva::EmVector center;
        center.v = _mm_loadu_ps(&sphere.m_pos10.x);
        reinterpret_cast<Eva::EmVector&>(volume.m_shape00.m_pos10) = MobTransform(center, matrix);
        reinterpret_cast<float&>(volume.m_shape00.m_size20) = sphere.m_radius20;
        volume.m_priority70 = sphere.m_priority24;
        hit->AddAttack(volume, 0);
    }
}

// 0x1400ddfe0: renders the portraits of the forms one after the other, a few frames apart.
void Mob::vf42() {
    MobBody* body = m_body4d8;
    if (body == nullptr) {
        return;
    }
    Common::PortraitManager* manager = Common::PortraitManager::GetInstancePtr();
    if (manager != nullptr && manager->IsInitialized() && m_portraitFrames9a0++ > 30) {
        for (int i = 0; i < 4; ++i) {
            unsigned int ids[4] = {m_portrait9a4[i], m_portrait9b4[i], m_portrait9c4[i], 0xfffffffe};
            for (unsigned int j = 0; j < 4; ++j) {
                unsigned int id = ids[j];
                if (id == 0xfffffffe) {
                    if (m_sub6430.m_portraitsDone118[i] == 0) {
                        int rendered = 1;
                        if (j != 0) {
                            for (unsigned int k = 0; k < j - 1; ++k) {
                                if (!manager->IsPortraitRendered(ids[k])) {
                                    rendered = 0;
                                }
                            }
                        }
                        if (rendered != 0) {
                            if ((m_stats0b0.m_flags00 & 0x90) == 0x90) {
                                RevertForm(0, 0);
                            }
                            m_sub6430.m_portraitsDone118[i] = 1;
                        }
                    }
                    continue;
                }
                if (id == Common::PortraitManager::PORTRAIT_UNIT_HANDLE_INVALID) {
                    continue;
                }
                if (m_sub6430.m_value0e0 == 1) {
                    m_vfx9e0.m_obj20->Hide();
                    MobVfxSystem* vfx = g_mob_vfx_system;
                    vfx->Func964270(&m_vfx9e0);
                    vfx->Func963A60(&m_vfx9e0);
                    if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
                        if (g_mob_battle_sys == nullptr || !g_mob_battle_sys->IsLocalPlayer(m_index44) ||
                            m_sub1fd0.m_value334 == 0) {
                            if ((m_flags68 & 1) == 0) {
                                m_vfx9e0.m_obj20->Func102810();
                            }
                        }
                    }
                    body->vf37();
                    m_sub6430.m_value0e0 = 0;
                }
                if (m_sub6430.m_portraitWait114 != 0) {
                    break;
                }
                int state = m_sub6430.m_portraitState0e4[i][j];
                if (state == 0) {
                    Func0D3250(this, j, i);
                    m_sub6430.m_portraitState0e4[i][j] = 1;
                    m_sub6430.m_portraitWait114 = 2;
                    return;
                }
                if (state == 1 && !manager->IsPortraitRendered(id)) {
                    m_sub6430.m_portraitWait114 = 2;
                    Common::PortraitRenderingSetupParam param;
                    param.prepare_user = this;
                    param.prepare = MobPortraitPrepare;
                    reinterpret_cast<int&>(param.edge_unk) = i;
                    param.finish_user = this;
                    param.finish = MobPortraitFinish;
                    param.draw_color_user = this;
                    param.draw_color = MobPortraitDrawColor;
                    param.draw_normal_user = this;
                    param.draw_normal = MobPortraitDrawNormal;
                    param.set_light_user = this;
                    param.set_light = MobPortraitSetLight;
                    param.get_light_user = this;
                    param.get_light = MobPortraitGetLight;
                    if (manager->SetupPortraitRendering(id, param)) {
                        body->vf36(m_index44 + 1);
                        return;
                    }
                }
            }
        }
    }
    if (m_sub6430.m_portraitWait114 > 0) {
        --m_sub6430.m_portraitWait114;
    }
}

// Shows the effects of a support on both fighters, at most once in 8 seconds.
__forceinline void Mob::ShowSupport(int from, int to, int kind) {
    MobBattleSys* sys = g_mob_battle_sys;
    Mob* target = sys != nullptr && static_cast<unsigned int>(to) < 14 ? sys->m_mobs3a58[to] : nullptr;
    Mob* giver = sys != nullptr && static_cast<unsigned int>(from) < 14 ? sys->m_mobs3a58[from] : nullptr;
    if (MobIsInBattle(giver) == 0 || MobIsInBattle(target) == 0 || sys->Func155E40() != 0) {
        return;
    }
    float* timer = &reinterpret_cast<float&>(giver->m_count26d8[to]);
    if (*timer <= 0.0f) {
        MobVfxSystem* vfx = g_mob_vfx_system;
        MobVfxParam param;
        param.m_effectId00 = g_mob_support_effects[kind];
        giver->m_arr2358[to].SetFirst(target);
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(&giver->m_arr2358[to]);
        vfx->Play(&param, 0, 0, 0, -1, -1);
        param.m_effectId00 = g_mob_support_target_effects[kind];
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(&giver->m_arr2518[to]);
        giver->m_arr2518[to].SetSecond(target);
        vfx->Play(&param, 0, 0, 0, -1, -1);
        *timer = 8.0f;
    }
}

// 0x1400e7500: gives another fighter ki, stamina, health or a factor from the support values of this one.
void Mob::GiveSupport(int from, int to, int kind) {
    MobBattleSys* sys = g_mob_battle_sys;
    Mob* target = sys != nullptr && static_cast<unsigned int>(to) < 14 ? sys->m_mobs3a58[to] : nullptr;
    Mob* giver = sys != nullptr && static_cast<unsigned int>(from) < 14 ? sys->m_mobs3a58[from] : nullptr;
    if (target == nullptr || giver == nullptr) {
        return;
    }
    MobStatsB0 stats = target->m_stats0b0;
    switch (kind) {
    case 0:
        target->AddKi(m_stats0b0.m_factor0fc, 1);
        break;
    case 1: {
        float value = stats.m_hp0bc + m_stats0b0.m_factor100;
        stats.m_hp0bc = value < stats.m_factor0c0 ? value : stats.m_factor0c0;
        target->m_stats0b0 = stats;
        break;
    }
    case 2:
        target->Heal(m_stats0b0.m_factor104);
        break;
    case 3:
        target->m_sub2328.m_scale20 = m_stats0b0.m_factor108;
        break;
    case 4:
        target->m_sub2328.m_scale24 = m_stats0b0.m_factor10c;
        break;
    case 5:
        target->m_sub2328.m_scale28 = m_stats0b0.m_factor110;
        break;
    }
    if (kind < 0) {
        return;
    }
    ShowSupport(from, to, kind);
    if (kind < 6) {
        g_mob_battle_stats->Func179B50(giver->m_index44, m_seconds7c);
    }
}

// 0x1400e8220: keeps the list of the fighters that aim at this one and lets go of the one it answers.
void Mob::UpdateLockers(float frames) {
    Mob* self = this;
    MobLockerSearch search = {this, &self};
    Mob* locker = search.Find();
    if (locker != nullptr) {
        int own = m_sub1fd0.m_value230 == 3 && (m_sub1fd0.m_id234 < 0 || locker->m_index44 == m_sub1fd0.m_id234);
        int index = (own ? this : locker)->m_index44;
        if (index >= 0 && static_cast<unsigned int>(index) < 14 && m_sub1fd0.m_slot_count2e8 == 0) {
            m_sub1fd0.m_id2ec = index;
            m_sub1fd0.m_slot_count2e8 = 1;
            m_sub1fd0.Func110E60();
            MobAimAt(this, locker, 0);
        }
    }
    for (unsigned int i = 0; i < 14; ++i) {
        MobSub1FD0::Slot& slot = m_sub1fd0.m_slots240[i];
        Mob* owner = MobGetByIndex(i);
        Mob* other = MobGetByIndex(slot.m_id);
        if (slot.m_lo != 0) {
            slot.Time() -= frames;
            if (slot.Time() < 0.0f) {
                slot.Clear();
                if (owner != nullptr && owner->m_sub1fd0.HasRequest()) {
                    owner->m_sub1fd0.ClearRequest();
                }
            }
            if (other == nullptr || other->vf62() != 0) {
                slot.Clear();
                if (owner != nullptr) {
                    owner->m_sub1fd0.ClearRequest();
                }
            }
        }
        if (slot.m_lo == 0 && (m_sub1fd0.m_id2ec < 0 || static_cast<int>(i) == m_sub1fd0.m_id2ec) && m_sub1fd0.m_slot_count2e8 != 0) {
            m_sub1fd0.m_slot_count2e8 = 0;
            m_sub1fd0.m_id2ec = -1;
        }
    }
    if (m_sub1fd0.m_slot_count2e8 != 0) {
        Mob* target = static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1 ? m_sub1fd0.m_target050 : nullptr;
        if (target == nullptr || target->vf62() != 0) {
            int index = m_sub1fd0.m_id2ec;
            m_sub1fd0.m_slot_count2e8 = 0;
            if (index >= 0 && static_cast<unsigned int>(index) < 14) {
                m_sub1fd0.m_slots240[index].Clear();
                Mob* owner = MobGetByIndex(m_sub1fd0.m_id2ec);
                if (owner != nullptr) {
                    owner->m_sub1fd0.ClearRequest();
                }
            }
            m_sub1fd0.m_id2ec = -1;
        }
    }
}

// 0x1400c15b0: turns the command that the input gave into a state: its skill, its transformation or its team attack.
void Mob::vf59() {
    if (vf62() != 0 || IsRemoteKind()) {
        return;
    }
    int state = m_sub11d0.m_state3f0;
    if (state == 0x39 || (m_flags64 & 0x40) != 0) {
        GetCommand()->ClearInputRing();
        return;
    }
    if ((m_flags64 & 0x20) != 0) {
        int free;
        if (state == 0x12) {
            free = GetCommand()->m_bufferedResultEA0.m_resolvedEntry20.m_receiverType4c == 1 &&
                   (GetCommand()->vf37(1, 0) != 0 || GetCommand()->vf37(2, 0) != 0 ||
                    GetCommand()->vf37(0x200, 0) != 0 || GetCommand()->vf37(0x100000, 0) != 0);
        } else {
            free = vf58(5, nullptr) != 0;
        }
        if (free) {
            ChangeState(0x39);
            m_flags64 &= ~0x20u;
            return;
        }
    }
    Command* command = GetCommand();
    if (command->m_resultE10.m_bcmEntry10 == nullptr || static_cast<int>(command->m_resultE10.m_flags00) >= 0) {
        return;
    }
    if ((m_flags54 & 0x4000000) != 0 || (m_flags5c & 0x10) != 0 || MobFunc1205D0(this) != 0) {
        return;
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->GetTagTeams()->IsBusy(m_index44) != 0) {
        return;
    }
    if ((m_flags54 & 0x100) != 0) {
        const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
        if (skill != nullptr) {
            std::string name(skill);
            std::string kaioken("KFS");
            if (name == kaioken) {
                return;
            }
        }
    }
    const BcmEntry* entry = &command->m_resultE10.m_resolvedEntry20;
    if (entry != nullptr && (entry->m_receiverType4c == 3 || entry->m_receiverType4c == 4 || entry->m_receiverType4c == 11) &&
        reinterpret_cast<const MobAction&>(m_sub11d0).HasType0FFunc0C(command->m_resultE10.m_resolvedEntry20.m_bacId20) != 0) {
        if (m_sub11d0.m_state3f0 == 0x35) {
            return;
        }
        const MobActionRef* ref = reinterpret_cast<const MobActionRef*>(entry);
        if (ref->m_airBacId2a >= 0) {
            if (IsAirborne(ref) == 0) {
                SetGrounded();
            } else {
                SetAirborne();
            }
        } else if ((entry->m_cancelFlags18 & 1) != 0) {
            SetGrounded();
        } else if ((entry->m_cancelFlags18 & 2) != 0) {
            SetAirborne();
        }
        int action = GetCommandAction(entry);
        if (g_mob_network->Func1FD910() != 0) {
            SystemUltReqData data;
            data.m_head.SetSession(m_index44);
            ++m_ultRequests27bc;
            data.m_head.m_sequence04 = m_ultRequests27bc;
            data.m_flags08 = command->m_resultE10.m_resolvedEntry20.m_receiverType4c == 3;
            data.m_unknown0a = static_cast<unsigned short>(action);
            CPacketSystemUltReq packet(&data);
            g_mob_network->Send(&packet, 2, 1);
        }
        ChangeState(0x35);
        return;
    }
    if (command->m_resultE10.m_resolvedEntry20.m_receiverType4c == 6) {
        if (m_sub11d0.m_state3f0 != 0x37 && g_mob_battle_sys->GetTagRequests()->Request(m_index44) != 0) {
            ChangeState(0x37);
        }
        return;
    }
    if (MobStateFunc120BB0(m_sub11d0.m_state3f0) != 0 && reinterpret_cast<const float*>(&m_value1e38)[1] <= 0.0f) {
        return;
    }
    ChangeState(0x12);
}

// Shakes the camera of the player who sees the hit when the hit asks for this kind.
// Gives the fighter to another kind of control.
__forceinline void Mob::HandOver(int kind) {
    if (m_controlKind50 == 0 || m_controlKind50 == 2) {
        vf25();
    }
    m_controlKind50 = kind;
}

__forceinline int Mob::ShakeForHit(void* system, const MobHitReport* report, int kind) {
    MobBattleSys* sys = static_cast<MobBattleSys*>(system);
    MobModeGate* gate = g_mob_mode_gate;
    if (gate == nullptr) {
        return 0;
    }
    if (sys->GetLocalPlayers()->Func92050() != m_index44 && gate->IsWatching(this) == 0 && sys->Func155F80() == 0) {
        return 0;
    }
    if (report->m_damage18 == -1 || report->m_shake2c != kind) {
        return 0;
    }
    gate->Shake(kind, report->GetShakeTime(), this);
    return 1;
}

// 0x1400cb140: takes in a hit of this fighter: hit stop, flags for the next cancel, camera shake, ki and the list of the fighters it hit.
void Mob::vf75(const MobHitReport* report) {
    if (report->m_attacker00 != this) {
        return;
    }
    if ((report->m_flags14 & 0x800) == 0) {
        if (report->m_stop1c < 0.0f) {
            m_value1ea8 = -1.0f;
        } else if (report->m_stop1c > m_value1ea8) {
            m_value1ea8 = report->m_stop1c;
        }
    }
    float stop = report->m_stop20;
    float slow = report->m_stop24;
    if (stop < 0.0f) {
        m_value1eac = -1.0f;
        m_value1eb0 = -1.0f;
    } else {
        if (stop > m_value1eac) {
            m_value1eac = stop;
        }
        if (slow > m_value1eb0) {
            m_value1eb0 = slow;
        }
    }
    if ((report->m_flags14 & 8) != 0) {
        m_flags54 |= 0x8000;
    }
    if ((report->m_flags14 & 5) == 0) {
        if (report->m_damage18 > 0) {
            m_flags54 |= 0x10000;
        }
    } else {
        m_flags54 |= 0x20000;
    }
    if ((report->m_flags14 & 0x100) != 0) {
        m_flags5c |= 0x2000;
    }
    if ((report->m_flags14 & 0x40) != 0) {
        if ((m_flags54 & 0x10000) != 0) {
            m_flags5c |= 0x4000;
        }
        m_flags54 &= 0xfffcffff;
    }
    if (report->m_state10 != 0) {
        ChangeState(report->m_state10);
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (report->m_damage18 != -1 && (static_cast<unsigned short>(report->m_shake2c - 14) <= 1 || static_cast<unsigned short>(report->m_shake2c) <= 2)) {
        MobModeGate* gate = g_mob_mode_gate;
        if (gate != nullptr && (IsLocalPlayer() || gate->IsWatching(this) != 0 || sys->Func155F80() != 0)) {
            gate->Shake(report->m_shake2c, report->GetShakeTime(), this);
        }
        if (m_bad_status.m_obj200 != nullptr) {
            reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, report->m_shake2c);
        }
    }
    int partner = sys->GetLocalMob()->m_stats0b0.HasPartner();
    int local = sys->GetLocalPlayers()->Func92050();
    if (partner != 0) {
        local = sys->GetMob(local)->m_stats0b0.m_partner300;
    }
    MobModeGate* gate = g_mob_mode_gate;
    if (gate != nullptr && (local == m_index44 || gate->IsWatching(this) != 0 || local == report->m_target08->m_index44 ||
                            sys->Func155F80() != 0) &&
        report->m_damage18 != -1 && report->m_shake2c == 6) {
        gate->Shake(6, report->GetShakeTime(), this);
    }
    ShakeForHit(sys, report, 10);
    if (ShakeForHit(sys, report, 7) && m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, 7);
    }
    ShakeForHit(sys, report, 8);
    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
        float ki = report->m_ki28;
        unsigned int flags = report->m_flags14;
        if (ki >= 0.0f && (flags & 0x20) == 0 && (flags & 2) == 0) {
            float gain = m_stats0b0.GetKiGain();
            if (m_sub1fd0.m_kind31c == 10) {
                gain = m_stats0b0.m_factor074;
            }
            ki *= gain;
            ki *= 0.125f;
            if (static_cast<unsigned int>(GetSkillType()) > 1 && (flags & 0x200) == 0) {
                AddKi(ki, 1);
            }
        }
    }
    MobLink link;
    link.m_id = report->m_value3c;
    link.m_mob = report->m_target08;
    reinterpret_cast<std::vector<MobLink>&>(m_sub1d40).push_back(link);
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && (report->m_flags14 & 0x10) != 0 && report->m_target08 != nullptr) {
        m_sub1fd0.Func110E60();
        MobAimAt(this, report->m_target08, 0);
    }
}

// 0x1400d2880: takes a network event about this fighter; 1 when it was used.
int Mob::vf06(NetPacketBase* packet) {
    if (static_cast<const MobNetHead*>(packet->m_data08)->m_session02 != m_index44 || packet->GetType() != 0x22) {
        return 0;
    }
    int handled = 0;
    switch (packet->GetSubType()) {
    case 0x26: {
        const MobNetHead* data = static_cast<const MobNetHead*>(MobGetPacketData(packet));
        if (data != nullptr && !IsRemoteKind() && data->m_index03 < 6) {
            reinterpret_cast<int*>(&m_unk2850)[data->m_index03] = data->m_sequence04;
            MobListIterator end = MobListRemove(m_list2840.Begin(), m_list2840.End(), this);
            m_list2840.Erase(end, m_list2840.End());
            handled = 1;
        }
        return handled;
    }
    case 0x28: {
        const MobNetKi* data = static_cast<const MobNetKi*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        handled = 1;
        m_stats0b0.m_ki05c = data->m_ki08;
        m_stats0b0.m_base78 = data->m_awoken0c;
        m_stats0b0.m_base7c = data->m_awoken10;
        m_stats0b0.m_hp0bc = data->m_stamina14;
        return handled;
    }
    case 0x29: {
        const MobNetPair* data = static_cast<const MobNetPair*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        g_mob_battle_sys->IsGbbMode();
        short index = data->m_fighter08;
        MobBattleSys* sys = g_mob_battle_sys;
        Mob* attacker = sys != nullptr && static_cast<unsigned short>(index) < 14 ? sys->m_mobs3a58[index] : nullptr;
        if (attacker != nullptr) {
            attacker->RecordKnockOut(this);
            m_knockedOutBy1fc8 = attacker->m_index44;
            reinterpret_cast<Mob*&>(sys->m_pad3ac8[0]) = this;
        }
        int side = 0;
        int team = g_mob_battle_sys->GetPlayerSigned(m_index44)->m_side0f8;
        if (team >= 0) {
            if (team <= 1) {
                side = 0;
            } else if (team == 2) {
                side = -1;
            }
        }
        g_mob_battle_sys->GetKoCounter()->Func17AA60(side + 1);
        handled = 1;
        return handled;
    }
    case 0x2a: {
        const MobNetPair* data = static_cast<const MobNetPair*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        unsigned short flags = data->m_value0a;
        Mob* other = nullptr;
        if (g_mob_battle_sys != nullptr) {
            other = MobGetByIndex(data->m_fighter08);
        }
        unsigned short first = flags & 1;
        unsigned short second = flags & 2;
        unsigned short stay = flags & 4;
        if (other != nullptr) {
            Func0E7460(other, first, second != 0, stay != 0);
        } else if (stay != 0) {
            m_flags60 |= 0x40000;
        }
        handled = 1;
        return handled;
    }
    case 0x2b: {
        const MobNetPair* data = static_cast<const MobNetPair*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys == nullptr) {
            handled = 1;
        return handled;
        }
        MobQuestSys* quest = g_mob_quest_sys;
        if (quest != nullptr) {
            if (sys->IsGbbMode() != 0) {
                if (quest->Func80F3C0(static_cast<short>(data->m_value0a), this, 0) == 0) {
                    return handled;
                }
                if (static_cast<unsigned short>(data->m_fighter08) < 14) {
                    Mob* other = sys->m_mobs3a58[data->m_fighter08];
                    if (other != nullptr && quest->Func80F3C0(static_cast<short>(data->m_value0a), other, 0) == 0) {
                        return handled;
                    }
                }
            }
            sys = g_mob_battle_sys;
        }
        if (sys != nullptr && data->m_fighter08 >= 0 && static_cast<unsigned short>(data->m_fighter08) < 14) {
            Mob* other = sys->m_mobs3a58[data->m_fighter08];
            if (other != nullptr) {
                StartClash(other);
            }
        }
        handled = 1;
        return handled;
    }
    case 0x2c: {
        const MobNetPair* data = static_cast<const MobNetPair*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        if (m_index44 == data->m_fighter08 && IsRemoteKind()) {
            PlayEntranceEffects();
        }
        handled = 1;
        return handled;
    }
    case 0x2d: {
        const MobNetPair* data = static_cast<const MobNetPair*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        if (m_index44 == data->m_fighter08 && IsRemoteKind()) {
            m_value6690 = static_cast<short>(data->m_value0a);
        }
        handled = 1;
        return handled;
    }
    case 0x2e: {
        const MobNetScores* data = static_cast<const MobNetScores*>(MobGetPacketData(packet));
        if (data == nullptr) {
            return handled;
        }
        if (m_index44 == data->m_head.m_session02 && IsRemoteKind()) {
            // Up to three of the six values are in the packet.
            unsigned int count = 0;
            do {
                if ((data->m_mask08 & 1) != 0) {
                    m_stats0b0.m_values314[0] = data->m_values0c[count++];
                }
                if ((data->m_mask08 & 2) != 0) {
                    m_stats0b0.m_values314[1] = data->m_values0c[count++];
                }
                if (count >= 3) {
                    break;
                }
                if ((data->m_mask08 & 4) != 0) {
                    m_stats0b0.m_values314[2] = data->m_values0c[count++];
                }
                if (count >= 3) {
                    break;
                }
                if ((data->m_mask08 & 8) != 0) {
                    m_stats0b0.m_values314[3] = data->m_values0c[count++];
                }
                if (count >= 3) {
                    break;
                }
                if ((data->m_mask08 & 0x10) != 0) {
                    m_stats0b0.m_values314[4] = data->m_values0c[count++];
                }
                if (count >= 3) {
                    break;
                }
                if ((data->m_mask08 & 0x20) != 0) {
                    m_stats0b0.m_values314[5] = data->m_values0c[count];
                }
            } while (0);
            m_stats0b0.m_values314[6] = data->m_total18;
        }
        handled = 1;
        return handled;
    }
    default:
        break;
    }
    int subType = packet->GetSubType();
    if (subType != 0x23 && subType != 0x25 && (m_flags70 & 2) == 0) {
        MobBattleSys* sys = g_mob_battle_sys;
        if (subType == 0x24) {
            if ((sys->IsGbbMode() != 0 && g_mob_quest_sys != nullptr && g_mob_quest_sys->Func0D0370() == 1) ||
                sys->Func155F70() != 0) {
                m_flags70 |= 0x4100000;
            }
            return 0;
        }
    }
    switch (packet->GetSubType()) {
    case 0x23:
        return Func0E4B20(packet);
    case 0x24:
        return Func0E4F10(packet);
    case 0x25: {
        MobNetHit hit;
        hit.Read(MobGetPacketData(packet));
        switch (GetControlKind()) {
        case 1:
        case 3:
            if (hit.m_slot3a != m_slot27cc) {
                if (xv2p_ProtectIsGbbMode() == 0) {
                    return handled;
                }
                MobQuestChara* chara = MobFindQuestChara(this);
                if (chara != nullptr && (chara->m_flags304 & 0x100) == 0) {
                    if (MobQuestPermits(4) == 0 || chara->m_state2dc == 2) {
                        return handled;
                    }
                }
            }
            break;
        }
        Func0DF3A0(&hit, 1);
        if (IgnoresHit(nullptr) != 0) {
            m_flags70 &= 0xff557ffa;
            m_flags54 &= 0xfffffffb;
            m_value273c = 0;
            m_value2834 = 0;
            return handled;
        }
        m_value273c = 1;
        reinterpret_cast<MobNetHit&>(m_pad2740[0]) = hit;
        SetSequence34(static_cast<const MobNetHead*>(packet->m_data08)->m_sequence04);
        m_flags70 |= 0x200002;
        handled = 1;
        return handled;
    }
    }
    return 0;
}

// 0x1400d34a0: takes the stats, the size and the voice of the character from its files.
void Mob::vf16(int start, int keep) {
    int flags = m_setupFlags48;
    for (int i = 0; i < 0x56; ++i) {
        if (m_sub11d0.m_states3f8[i] == nullptr) {
            m_sub11d0.m_states3f8[i] = vf80(i);
        }
    }
    int partner = m_stats0b0.m_partner300;
    m_stats0b0 = g_mob_default_stats;
    MobCharacterFiles* files = m_files4d0;
    if (files != nullptr) {
        const MobCharaFile* file = reinterpret_cast<MobCharaFile*>(files->m_bcs00);
        int chara = file->m_charad0;
        m_stats0b0.m_model0c = chara;
        int costume = file->m_costumed4;
        m_stats0b0.m_value10 = costume;
        m_stats0b0.m_character04 = chara;
        m_stats0b0.m_partSet08 = costume;
        if (keep != 0) {
            m_stats0b0.m_partnerChara334 = chara;
            m_stats0b0.m_partnerCostume338 = costume;
        }
        m_stats0b0.m_bodyPartSet14 = file->m_bodyPartSet160;
        m_stats0b0.m_partner300 = partner;
        *reinterpret_cast<void**>(&m_obj3f0) = reinterpret_cast<MobCharaFile*>(files->m_bcs00)->Func2980B0();
        MobBodySphere* spheres = reinterpret_cast<MobBodySphere*>(m_stats0b0.m_unknown258 + 0x08);
        const MobBodySize* size = reinterpret_cast<MobCharaFile*>(m_files4d0->m_bcs00)->m_size08;
        if (size != nullptr) {
            m_stats0b0.m_centerHeight24c = size->m_centerHeight38;
            if (size->m_radius3c > 0.0f) {
                m_stats0b0.m_radius250 = size->m_radius3c;
            }
            if (size->m_height40 > 0.0f) {
                m_stats0b0.m_height254 = size->m_height40;
            }
            if ((flags & 4) != 0) {
                m_stats0b0.m_flags00 |= 0x20;
            }
        }
        int set = 0;
        if (m_stats0b0.m_bodyPartSet14 >= 0) {
            set = m_stats0b0.m_bodyPartSet14;
        }
        int id = m_stats0b0.m_model0c;
        if (MobCharCodeToId("BRL") == id || MobCharCodeToId("TM1") == id) {
            spheres[0].m_radius20 = 0.8f;
            spheres[0].m_pos10.y = -0.4f;
            spheres[1].m_radius20 = 0.5f;
            spheres[2].m_bone00 = 1;
            spheres[2].m_radius20 = 0.6f;
        }
        if (MobCharCodeToId("DM2") == id) {
            spheres[0].m_radius20 = 1.2f;
            spheres[1].m_radius20 = 0.8f;
        }
        if (g_mob_chara_db != nullptr) {
            MobBodyScales* scales = g_mob_chara_db->GetBodyScales();
            if (scales != nullptr) {
                const MobBodyScale* scale = scales->Find(id, set);
                if (scale != nullptr) {
                    if (scale->m_radius18 > 0.0f) {
                        m_stats0b0.m_radius250 *= scale->m_radius18;
                    }
                    if (scale->m_height1c > 0.0f) {
                        m_stats0b0.m_height254 *= scale->m_height1c;
                    }
                    for (int i = 0; i < 3; ++i) {
                        if (spheres[i].m_bone00 == 2 && scale->m_sphere10 > 0.0f) {
                            spheres[i].m_radius20 *= scale->m_sphere10;
                        }
                        if (spheres[i].m_bone00 == 4 && scale->m_sphere14 > 0.0f) {
                            spheres[i].m_radius20 *= scale->m_sphere14;
                        }
                    }
                }
            }
        }
    }
    if (MobIsAvatar(m_stats0b0.m_model0c) != 0) {
        m_stats0b0.m_flags00 |= 1;
    }
    m_body4d8->vf43();
    m_vfx9e0.m_obj20->Func102720();
    if (m_bad_status.m_obj208 != nullptr) {
        m_bad_status.m_obj208->Func2A0800(m_body4d8, m_mode40);
    }
    MobSight& view = reinterpret_cast<MobSight&>(m_stats0b0.m_unknown178[8]);
    float width = std::tan(view.m_fovX00 * 0.5f);
    float height = std::tan(view.m_fovY04 * 0.5f);
    view.m_frustum0c.SetPerspectiveFovLH(view.m_fovY04, width / height, 0.1f, view.m_far08);
    if (static_cast<unsigned int>(m_mode40 - 1) <= 1) {
        reinterpret_cast<Eva::EmFrustum*>(reinterpret_cast<unsigned char*>(this) + 0x673c)->SetPerspectiveFovLH(0.610865f, 2.66128f, 0.1f, 6.0f);
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44) && (m_stats0b0.m_flags00 & 1) != 0) {
        reinterpret_cast<int&>(m_stats0b0.m_unknown178[0xd0]) = -1;
    }
    if ((flags & 8) != 0) {
        m_flags74 |= 0x700;
        for (unsigned int i = 0; i < 10; ++i) {
            m_body4d8->SetLayerWeight(i, 1.0f, 3);
        }
    } else if ((flags & 0x10) != 0) {
        m_flags74 |= 0x100;
        m_flags74 &= ~0x400u;
        m_flags74 |= 0x200;
        for (unsigned int i = 0; i < 10; ++i) {
            m_body4d8->SetLayerWeight(i, 1.0f, 3);
        }
    }
    if (m_stats0b0.m_partner300 < 0 && m_files4d0 != nullptr) {
        MobCharaFile* file = reinterpret_cast<MobCharaFile*>(m_files4d0->m_bcs00);
        int soundBank = file->GetSoundBank(0);
        int voiceBank = file->GetVoiceBank(0);
        if (file->m_hasFallback108 != 0) {
            const MobSoundBanks* sound = g_mob_sound;
            if (soundBank < 0 || sound->IsBankLoaded(soundBank) == 0) {
                soundBank = file->GetSoundBank(1);
            }
            if (voiceBank < 0 || sound->IsBankLoaded(voiceBank) == 0) {
                voiceBank = file->GetVoiceBank(1);
            }
        }
        reinterpret_cast<int*>(m_obj9d8)[2] = soundBank;
        reinterpret_cast<int*>(m_obj9d8)[3] = voiceBank;
    }
    if (start != 0) {
        vf34();
    }
}

// 0x1400d3d50: end of the frame: head, action, places on the ground, effects of the skills and who controls the fighter.
void Mob::vf41() {
    MobBody* body = m_body4d8;
    if (body == nullptr) {
        return;
    }
    int still = 0;
    if ((m_flags54 & 0x2000) != 0 || g_mob_battle_sys->Func156120(this) != 0) {
        still = 1;
    }
    if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) <= 2) {
        still = 1;
    }
    if (GetFpfValue() == 0) {
        float weight = 0.7f;
        unsigned int flags = 0;
        MobBody* targetBody;
        Mob* target = m_sub1fd0.GetTarget();
        if (target != nullptr) {
            targetBody = target->m_body4d8;
        } else {
            targetBody = nullptr;
        }
        if (target != nullptr || m_sub1fd0.Func10F420() != nullptr || m_sub1fd0.Func10F260() != nullptr) {
            flags = (m_flags54 >> 20) & ((m_flags54 & 0x30) != 0 ? 0x1d : 0x1f);
        }
        if ((flags & 1) == 0) {
            weight = 0.8f;
        }
        if (still != 0) {
            weight = 0.0f;
        }
        int bone = -1;
        if (target != nullptr && target->m_sub1fd0.m_value014 > 1) {
            bone = m_sub1fd0.Func10F1F0();
        }
        Eva::EmVector pos = Eva::EmMathConst::vZero;
        MobPointSource* source = m_sub1fd0.Func10F420();
        if (source != nullptr) {
            flags |= 0x10000;
            pos = *source->vf11();
        }
        const MobLockOnTarget* lock = static_cast<const MobLockOnTarget*>(m_sub1fd0.Func10F260());
        if (lock != nullptr) {
            pos = lock->m_posd0;
            flags |= 0x10000;
        }
        MobBattleObj4A80* scene = g_mob_battle_sys->m_obj4a80;
        if (scene != nullptr && scene->Func182870() != 0) {
            if (scene->HasLook(m_index44) != 0) {
                flags |= scene->GetLookFlags(m_index44) | 0x10000;
                pos = scene->GetLookPos(m_index44);
            }
            float look = scene->GetLookWeight(m_index44);
            if (look > 0.0f) {
                weight = look;
            }
        }
        body->vf92(weight, 0.0f, flags, targetBody, bone, pos);
        m_sub1fd0.m_value308 = *body->vf94();
    }
    if (GetFpfValue() == 0) {
        body->vf93();
    }
    if (GetFpfValue() == 0) {
        Eva::EmMatrix place;
        SetRotationFromAngles(&place, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
        reinterpret_cast<Eva::EmVector*>(&place)[3] = m_pos1a70;
        m_bad_status.m_obj208->Func2A0900(&place, this, 0);
    }
    if (GetFpfValue() == 0 && (xv2p_ProtectIsGbbMode() == 0 || g_mob_battle_sys->m_value6f28 == 0)) {
        body->vf04(m_seconds7c, (m_flags60 >> 6) & 1);
    }
    MobSub11D0* action = &m_sub11d0;
    action->Invoke(&MobSub11D0::vf10);
    action->Invoke(&MobSub11D0::vf16);
    action->Invoke(&MobSub11D0::vf24);
    action->Invoke(&MobSub11D0::vf15);
    action->Invoke(&MobSub11D0::vf29);
    action->Invoke(&MobSub11D0::vf13);
    action->Invoke(&MobSub11D0::vf14);
    action->Invoke(&MobSub11D0::vf20);
    action->Invoke(&MobSub11D0::vf17);
    action->Invoke(&MobSub11D0::vf30);
    action->Invoke(&MobSub11D0::vf36);
    action->Invoke(&MobSub11D0::vf37);
    action->Invoke(&MobSub11D0::vf38);
    action->Invoke(&MobSub11D0::vf39);
    if (still == 0) {
        int value = m_sub1fd0.m_value174;
        if ((static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1 && m_sub1fd0.m_target050 != nullptr &&
             m_sub1fd0.m_target050->IsRemoteKind()) || value != 0) {
            vf55();
        }
        action->Func0F6C90();
    }
    int frame = m_startFrame84;
    m_sub1cf0.Update(this, frame);
    frame = m_startFrame84;
    m_sub1d04.Update(this, frame);
    if (Common::Scene::GetInstancePtr() != nullptr) {
        Common::GrassActionManager& grass = Common::Scene::GetInstancePtr()->GetGrassActionManager();
        Common::GrassActionManager::GrassActionCharaParam param;
        param.pos = m_pos1a70;
        param.power = std::sqrt(m_vec1ad0.y * m_vec1ad0.y + m_vec1ad0.x * m_vec1ad0.x + m_vec1ad0.z * m_vec1ad0.z);
        if (m_index44 < 10) {
            grass.SetGrassActionCharaParam(param, static_cast<unsigned int>(m_index44));
        }
        if (m_index44 == 0) {
            grass.SetActionMapAreaCenter(m_pos1a70);
        }
    }
    if ((m_flags78 & 0x2000) != 0) {
        if ((m_flags64 & 1) != 0) {
            m_flags64 &= ~3u;
            m_sub1fd0.m_id2f0 = -1;
        }
    } else {
        ++m_sub1fd0.m_id2f0;
        if ((m_flags64 & 1) == 0 && m_sub1fd0.m_id2f0 >= 5) {
            m_flags64 |= 1;
            m_sub1fd0.m_id2f0 = -1;
        }
        if (m_sub1fd0.m_id2f0 >= 5) {
            int off = 0;
            if ((m_flags64 & 2) != 0) {
                switch (m_sub11d0.m_state3f0) {
                case 1:
                case 0xd:
                case 0x12:
                    break;
                default:
                    off = 1;
                    break;
                }
            }
            if (off == 0 && (static_cast<unsigned int>(m_sub1fd0.m_target_mode164) > 1 || m_sub1fd0.m_target050 == nullptr)) {
                off = 1;
            }
            if (off != 0) {
                m_flags64 &= ~3u;
                m_sub1fd0.m_id2f0 = -1;
            }
        }
        if ((m_flags64 & 2) != 0) {
            const float* pad = nullptr;
            if (GetCommand() != nullptr) {
                pad = *reinterpret_cast<const float* const*>(reinterpret_cast<const unsigned char*>(GetCommand()) + 0xd48);
            }
            SetPitch(m_motion1cb0[2] + pad[0x45] * 0.075f, 0);
            SetYaw(m_motion1cb0[0] + pad[0x44] * 0.075f, 0);
        }
    }
    for (int i = 0; i < 9; ++i) {
        std::vector<MobSetEffect*>& effects = reinterpret_cast<std::vector<MobSetEffect*>&>(m_vec18a0[i]);
        std::vector<MobSetEffect*>& ended = reinterpret_cast<std::vector<MobSetEffect*>&>(m_vec1978[i]);
        for (std::vector<MobSetEffect*>::iterator it = effects.begin(); it != effects.end();) {
            MobSetEffect* effect = *it;
            if (effect != nullptr) {
                if (effect->IsAlive() != 0 && !MobHasEffect(ended, effect)) {
                    ++it;
                } else {
                    it = effects.erase(it);
                }
            }
        }
        ended.clear();
    }
    m_sub_a10.Func10D3D0();
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && (m_flags68 & 0x10) != 0 &&
        static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1) {
        Mob* target = m_sub1fd0.m_target050;
        if (target != nullptr && (target->m_flags78 & 4) != 0 && target->m_sub11d0.m_state3f0 == 0xf &&
            target->m_stats0b0.m_factor054 * 0.01f * target->m_sub1d04.m_value18 >= target->m_stats0b0.m_value50) {
            m_flags68 &= ~0x10u;
        }
    }
    MobBattleObj4AB8* voices = MobGetBattleObj4AB8();
    if (voices != nullptr) {
        voices->Func66AD0(voices->Func64CE0(this));
    }
    if (m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->Update(this);
    }
    float seconds = m_seconds7c;
    if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) <= 2) {
        seconds = 0.0f;
    }
    if (m_body4d8 != nullptr) {
        MobDrawAura(m_body4d8, &m_sub63f0);
        m_sub63f0.Advance(seconds);
    }
    m_stats0b0.m_value304 = m_stats0b0.m_maxKi060 <= m_stats0b0.m_ki05c;
    reinterpret_cast<bool&>(m_stats0b0.m_pad308[0]) = m_stats0b0.m_factor0c0 <= m_stats0b0.m_hp0bc;
    MobEventCast* cast = nullptr;
    if (xv2p_ProtectIsGbbMode() != 0) {
        cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->vf20();
        }
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && sys->Func156590() != 0 && sys->Func156360() == 0) {
        int joined = sys->Func155D50();
        int kind = GetControlKind();
        if (joined != 0) {
            if ((kind == 0 || kind == 2) && g_mob_network->Func1FD9C0(m_slot27cc) != 0) {
                if (g_mob_network->m_isHost54 != 0) {
                    HandOver(1);
                } else {
                    HandOver(3);
                }
                m_slot27cc = 0;
                if (cast != nullptr) {
                    cast->vf35(0);
                }
                sys->Func1535C0(this);
            }
        } else if (kind == 2 && g_mob_network->Func1FD9C0(m_slot27cc) != 0) {
            if (g_mob_network->m_isHost54 != 0) {
                HandOver(1);
            } else {
                HandOver(3);
            }
            m_slot27cc = 0;
            if (cast != nullptr) {
                cast->vf35(0);
            }
        }
    }
    m_flags70 &= 0xff557ffa;
    m_flags54 &= 0xfffffffb;
    m_value273c = 0;
    m_value2834 = 0;
}

// A button of the pad, at pad +0xf0 (GUESS: names).
struct MobPadButton {
    virtual void vf00(); virtual void vf01(); virtual void vf02();
    virtual void vf03(); virtual void vf04(); virtual void vf05();
    virtual int IsPressed();  // slot 6
};
__forceinline MobPadButton* Mob::GetPadButton() {
    const unsigned char* pad = m_state4e8 != nullptr ? static_cast<const unsigned char*>(m_state4e8->m_padd48) : nullptr;
    return *reinterpret_cast<MobPadButton* const*>(pad + 0xf0);
}

// Shows the local player the way to the goal of the stage.
__forceinline void Mob::UpdateGoalMarker(Eva::EmVector* pos) {
    MobGoalMarker*& marker = reinterpret_cast<MobGoalMarker*&>(m_pad2870[0]);
    MobBattleSys* sys = g_mob_battle_sys;
    int wanted = m_sub1fd0.Func10F490();
    if (marker == nullptr) {
        MobGoal* goal;
        if (wanted != 0 && (goal = sys->GetGoal()) != nullptr) {
            int id = goal->m_goal92c;
            if (id != -1) {
                m_sub1fd0.Func10F2D0(pos);
                if (sys->Func155F70() != 0) {
                    const char* lock = static_cast<const char*>(m_sub1fd0.Func10F260());
                    if (lock != nullptr) {
                        MobGate* gate = sys->GetGates()->Find(goal->m_stage928, reinterpret_cast<const std::string*>(lock + 0x28)->c_str());
                        if (gate != nullptr && gate->m_stage18 != 0 && sys->GetStageOf(m_index44) != gate->m_stage18) {
                            return;
                        }
                    }
                }
                sys = g_mob_battle_sys;
                marker = sys->GetGoalMarker();
                if (sys->Func155F70() != 0) {
                    marker->ShowFor(id, MobGetGoalStage(id, sys->GetStageOf(m_index44)));
                } else {
                    marker->Show(id);
                }
                marker->SetPos(pos);
            }
        }
    } else {
        m_sub1fd0.Func10F2D0(pos);
        marker->SetPos(pos);
        if (wanted == 0) {
            marker->Hide();
            marker = nullptr;
        }
    }
}

static const char s_skill_mgq[] = "MGQ";  // 0x140f6c424

// The button at pad +0x10 that asks an ally for help.
struct MobSupportButton {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual int IsPressed();  // slot 5
};

// 0x1400da910: the step of every frame: place, timers, state, movement, turning, ki and effects.
void Mob::vf37(float seconds) {
    Func0DD5A0();
    unsigned int startFlags = m_flags54;
    m_flags54 = startFlags & ~0x40u;
    m_seconds80 = m_seconds7c;
    reinterpret_cast<int&>(m_pad0088[0]) = m_startFrame84;
    float frames = seconds * 60.0f;
    m_seconds7c = seconds;
    m_startFrame84 = static_cast<int>(frames * 65536.0f);
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && (m_flags5c & 0x80) == 0 &&
        static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 3 && MobStateFunc120650(m_sub11d0.m_state3f0) == 0) {
        m_comboCount1e8c = 0;
        m_comboMob1e90 = nullptr;
    }
    if (m_obj9d8 != nullptr) {
        m_obj9d8->Func117760();
    }
    if (m_vfx9e0.m_obj20 != nullptr) {
        m_vfx9e0.m_obj20->Func102DD0(frames);
    }
    // The body shows its damage at half and at 30% of the health.
    if ((m_flags74 & 0x100) == 0 && g_mob_battle_sys->GetLocalPlayers()->Func0433E0() == 0) {
        float share = m_stats0b0.m_value50 / m_stats0b0.m_factor054;
        m_flags74 &= ~0x600u;
        if (share <= 0.3f) {
            m_flags74 |= 0x400;
        }
        if (share <= 0.5f) {
            m_flags74 |= 0x200;
        }
    }
    int mode;
    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
        mode = 0;
        m_value27b8 = 0;
    } else if (IsReplayed()) {
        mode = 1;
        m_value27b8 = 1;
    } else if (IsRemoteKind() && m_value273c != 1) {
        mode = 3;
        m_value27b8 = 3;
    } else {
        mode = 2;
        m_value27b8 = 2;
    }
    if ((m_flags54 & 0x2000) == 0) {
        ++m_value2738;
    }
    Func0EA5A0(frames);
    Func0EAA10(frames);
    Func0DD360(seconds);
    if (m_bad_status.m_obj1f8 != nullptr) {
        int frame = m_startFrame84;
        m_bad_status.m_obj1f8->Func11CED0(frame);
    }
    m_sub1fd0.Func10FBA0();
    Eva::EmVector startPos = m_pos1a70;
    if (IsRemoteKind()) {
        // Moves towards the place the other machine sent.
        MobBattleSys* battle = g_mob_battle_sys;
        if (battle != nullptr && battle->Func156210(g_mob_network->m_session50, m_index44) == 0) {
            m_flags70 &= ~0x2000u;
        }
        Eva::EmVector sent = Eva::EmMathConst::vW;
        HalfToVector(&sent, m_halfPos2748);
        if (MobFunc120BD0(this) == 0 || !IsInvincible()) {
            HalfToVector(&m_velocity1a90, m_halfVelocity274e);
        }
        if ((m_value273c != 0 && ((m_flags70 >> 19) & 1) != 0 && ((m_flags70 >> 21) & 1) == 0) || m_sub_a10.Func10D760() != 0) {
            Eva::EmVector& from = reinterpret_cast<Eva::EmVector&>(m_pad2818[8]);
            from = m_pos1a70;
            Eva::EmVector way = sent - m_pos1a70;
            float distance = way.y * way.y + way.x * way.x + way.z * way.z;
            int jump;
            if ((reinterpret_cast<const unsigned int&>(m_pad2760[0x14]) & 0x8000) != 0) {
                jump = 1;
            } else if ((m_flags70 & 0x2000) == 0) {
                jump = 1;
            } else {
                jump = distance > g_mob_far_distance ? 1 : 0;
            }
            if (m_sub_a10.Func10D760() != 0) {
                jump = 1;
                sent = m_sub_a10.Func10D4B0();
            }
            if (jump != 0) {
                m_flags70 |= 0x2000;
                Teleport(&sent);
                m_value2830 = 1.0f;
            } else {
                float share;
                if (distance < g_mob_near_distance) {
                    share = 0.5f;
                } else if (distance > g_mob_far_distance) {
                    share = 1.0f;
                } else {
                    share = (std::sqrt(distance) - 1.0f) * 0.25f + 0.5f;
                }
                m_value2830 = share;
                m_pos1a70 = (sent - m_pos1a70) * share + m_pos1a70;
            }
        } else if (m_value2830 < 1.0f) {
            Eva::EmVector way = sent - reinterpret_cast<const Eva::EmVector&>(m_pad2818[8]);
            float share = MobMin(m_value2830 + 0.1f, 1.0f);
            m_pos1a70 = way * (share - m_value2830) + m_pos1a70;
            m_value2830 = share;
        }
    }
    if (g_mob_battle_sys != nullptr) {
        // Effect 0x11 runs while a skill of a certain kind is held.
        int on = 0;
        int off = 0;
        if (g_mob_battle_sys->Func155E40() != 0) {
            off = m_value1a50 != 0;
        } else if (vf62() != 0) {
            off = m_value1a50 != 0;
        } else if (IsRemoteKind()) {
            if ((m_flags70 & 0x800) != 0 && m_value1a50 == 0) {
                on = 1;
            } else if ((m_flags70 & 0x1000) != 0 && m_value1a50 != 0) {
                off = 1;
            }
        } else {
            const MobSkillInfo* skill = GetSkillInfo(7);
            if (skill != nullptr && skill->m_value0c < 0) {
                Command* command = GetCommand();
                if (command != nullptr) {
                    int slot = (command->m_bufferedResultEA0.m_flags00 >> 8) & 0xf;
                    slot = slot != 0 ? slot - 1 : -1;
                    int noSlot = slot < 0;
                    int allowed = (m_flags58 & 3) == 0 && static_cast<int>(m_flags58) >= 0;
                    if (m_value1a50 != 0) {
                        if (allowed == 0 || command->vf12() == 0 || noSlot == 0) {
                            off = 1;
                        }
                    } else if (allowed != 0 && command->vf12() != 0 && noSlot != 0) {
                        on = 1;
                    }
                }
            }
        }
        if (off != 0) {
            m_value1a50 = 0;
            MobVfxParam param;
            param.m_owner08 = &m_vfx9e0;
            param.m_effectId00 = 0x11;
            g_mob_vfx_system->Play(&param, 0, 2, 1, -1, -1);
        } else if (on != 0) {
            m_value1a50 = 1;
            MobVfxParam param;
            param.m_owner08 = &m_vfx9e0;
            param.m_effectId00 = 0x11;
            g_mob_vfx_system->Play(&param, 0, 2, 0, -1, -1);
        }
    }
    // Fighters it knocked out count again once they are back.
    for (int i = 0; i < 14; ++i) {
        if (m_knockOutBy1f48[i] >= 0) {
            Mob* mob = MobGetByIndex(i);
            if (mob == nullptr) {
                m_knockOutBy1f48[i] = -1;
                m_knockedOut1f80[i] = 0;
            } else if (m_knockedOut1f80[i] != 0) {
                if (mob->vf62() != 0) {
                    m_knockedOut1f80[i] = 0;
                }
            } else if (mob->vf62() == 0) {
                m_knockOutBy1f48[i] = -1;
                m_knockedOut1f80[i] = 0;
            }
        }
    }
    if (Timer1e38(1) > 0.0f) {
        // Where the fighter will be when the hit stop ends, or the wall before it.
        Eva::EmVector pos = GetPosInline();
        pos.y += m_stats0b0.m_centerHeight24c;
        m_vec1f20 = m_velocity1a90 * Timer1e38(1) + pos;
        Eva::EmVector from = GetPosInline();
        from.y += m_stats0b0.m_centerHeight24c;
        Eva::EmVector to = m_vec1f20;
        Eva::EmVector wall = Eva::EmMathConst::vW;
        float share = 0.0f;
        if (MobBodyCastRay(m_owned4e0->GetBody(), &from, &to, 0x1f, &wall, nullptr, &share)) {
            m_vec1f20 = (wall - from) * (share * 0.9f) + from;
        }
        m_vec1f20.w = 1.0f;
    }
    m_sub_b10.Func10A1D0();
    if (m_bad_status.m_obj210 != nullptr) {
        m_bad_status.m_obj210->Func115080(seconds);
    }
    float rate = Func0EB1C0(frames);
    if (Common::IsRenderRate60() == 0 && rate != frames) {
        m_seconds7c = rate * (1.0f / 60.0f);
        m_startFrame84 = static_cast<int>(m_seconds7c * 3932160.0f);
    }
    if (m_sub11d0.m_state3f0 == 0x12) {
        const char* skill = static_cast<const char*>(reinterpret_cast<const MobAction&>(m_sub11d0).GetActiveSkillData());
        if (skill != nullptr && (std::strcmp(skill, s_skill_ord) == 0 || std::strcmp(skill, s_skill_ckd) == 0)) {
            MobRide* ride = nullptr;
            if (g_mob_battle_sys != nullptr && static_cast<unsigned int>(m_index44) < 8) {
                ride = g_mob_battle_sys->GetRide(m_index44);
            }
            if (ride != nullptr && ride->vf28() <= 0.0f) {
                m_invincibleTime1e98 = 0.0f;
            }
        }
    }
    if ((m_flags54 & 0x2000) == 0 || IsRemoteKind()) {
        if (m_invincibleTime1e98 > 0.0f) {
            float step = IsRemoteKind() ? frames : rate;
            m_invincibleTime1e98 -= step;
            if (m_invincibleTime1e98 < 0.0f || m_invincibleTime1e98 < step - 1.0f) {
                m_invincibleTime1e98 = 0.0f;
            }
        }
        if (m_time1ea0 > 0.0f) {
            if (!IsRemoteKind()) {
                frames = rate;
            }
            m_time1ea0 -= frames;
            if (m_time1ea0 < 0.0f || m_time1ea0 < frames - 1.0f) {
                m_time1ea0 = 0.0f;
            }
        }
    }
    if (m_mode40 == 1 || m_mode40 == 2) {
        switch (m_sub11d0.m_state3f0) {
        case 0xf:
        case 0x16:
        case 0x1f:
            m_obj9d8->Func117270(0, 0x36);
            break;
        }
    }
    if ((m_flags54 & 0x2000) != 0) {
        return;
    }
    m_flags54 &= ~0x8000u;
    m_body4d8->vf77(&Eva::EmMathConst::vZero);
    if (m_value1eac > 0.0f) {
        if (m_sub11d0.m_value0d0 == -1) {
            m_value1eac -= rate - 1.0f;
        } else {
            m_value1eac -= rate;
        }
    }
    if (m_rateFrames2728 > 0) {
        m_rateFrames2728 -= m_startFrame84;
        if (m_rateFrames2728 <= 0) {
            m_sub11d0.m_rate0f8 = m_rateAfter272c;
        }
    }
    if (m_value286c > 0.0f) {
        m_value286c -= seconds;
        if (m_value286c < 0.0f) {
            m_value286c = 0.0f;
        }
    }
    int state = m_sub11d0.m_state3f0;
    if (static_cast<unsigned int>(state - 0xe) > 1 && (m_flags54 & 0x30) == 0) {
        Timer1e38(2) = 0.0f;
    }
    if (Timer1e38(0) > 0.0f) {
        Timer1e38(0) -= rate;
    }
    if (Timer1e38(1) > 0.0f) {
        Timer1e38(1) -= rate;
    }
    if (state == 0xf && Timer1e38(2) > 0.0f) {
        Timer1e38(2) -= rate;
    }
    if (Timer1e38(3) > 0.0f) {
        Timer1e38(3) -= rate;
    }
    if (Timer1e38(4) > 0.0f) {
        Timer1e38(4) -= rate;
    }
    m_sub1fd0.m_track300 = 0;
    if (m_sub1fd0.m_breakTime2f8 > 0.0f) {
        float scale = 1.0f;
        MobBattleObj4AB8* skills = MobGetBattleObj4AB8();
        if (skills != nullptr) {
            skills->Func64E60(this, &scale);
        }
        m_sub1fd0.m_breakTime2f8 -= rate / scale;
        if (m_sub1fd0.m_breakTime2f8 < 0.0f) {
            m_sub1fd0.m_breakTime2f8 = 0.0f;
            m_sub1fd0.m_track300 = 1;
            m_sub1fd0.m_damage304 = 0.0f;
        }
    }
    if (m_value1f3c > 0.0f) {
        m_value1f3c -= rate;
    }
    m_value1b50 -= m_startFrame84;
    if (m_value1b50 < 0) {
        ClearContacts();
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr) {
        for (int i = 0; i < 8; ++i) {
            if (sys->GetMob(i) == nullptr) {
                RemoveContact(i, m_contacts1b30[i]);
            }
        }
    }
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && xv2p_ProtectIsGbbMode() && g_mob_battle_sys->Func155F70()) {
        MobQuestChara* chara = MobFindQuestChara(this);
        if (chara != nullptr && chara->m_value358 == 0 && vf62() != 0 && m_sub11d0.m_state3f0 == 0xf &&
            (m_flags60 & 0x400) == 0) {
            ChangeState(0x53);
        }
    }
    if (!IsReplayed() && m_sub1fd0.m_value334 != 0 && g_mob_mode_gate != nullptr) {
        if ((m_flags74 & 1) == 0) {
            if (g_mob_mode_gate->Func0B9360() == 0) {
                m_flags74 |= 1;
            }
            if ((m_flags68 & 1) != 0) {
                MobFunc1051B0(this);
            }
        }
        int down = 0;
        if (vf62() != 0 || MobStateFunc120650(m_sub11d0.m_state3f0) != 0) {
            down = 1;
        }
        if ((g_mob_mode_gate->Func0B9260(0) != 1 || down != 0) && !IsReplayed()) {
            if ((m_flags68 & 1) == 0) {
                m_flags78 &= 0xffff7fdf;
            }
            MobModeGate* gate = g_mob_mode_gate;
            if (gate->Func0B9260(0) == 1) {
                int mask = 0x70000;
                gate->Func0B8C70(0, &mask);
            }
            if (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44)) {
                m_flags74 &= ~1u;
                if ((m_flags68 & 1) != 0) {
                    MobFunc105290(this);
                }
                if (m_sub1fd0.m_value334 != 0) {
                    m_vfx9e0.m_obj20->Func102810();
                }
            }
            m_sub1fd0.m_value334 = 0;
        }
    }
    Func0EB3B0(rate);
    Func0EBAD0(m_seconds7c);
    sys = g_mob_battle_sys;
    if (sys != nullptr && vf62() == 0) {
        for (int i = 0; i < 14; ++i) {
            Mob* mob = MobGetByIndex(i);
            if (mob != nullptr && MobIsInBattle(mob) != 0) {
                int giver = mob->m_index44;
                int taker = m_index44;
                if (giver != taker && mob->m_sub2328.m_value2c != 0) {
                    int kind = reinterpret_cast<const int*>(&mob->m_stats0b0)[0x5c];
                    if (sys->Func156480(giver, taker) != 0) {
                        GiveSupport(giver, taker, kind);
                    }
                }
            }
        }
    }
    for (int i = 0; i < 14; ++i) {
        float& left = reinterpret_cast<float&>(m_count26d8[i]);
        if (left > 0.0f) {
            left -= rate;
            if (left <= 0.0f) {
                left = 0.0f;
                g_mob_vfx_system->Func963930(reinterpret_cast<Vfx::IVfxOwner*>(&m_arr2358[i]), 0xffffffff, -1);
                g_mob_vfx_system->Func963930(reinterpret_cast<Vfx::IVfxOwner*>(&m_arr2518[i]), 0xffffffff, -1);
            }
        }
    }
    UpdateDelayedState();
    UpdateLockers(rate);
    if (m_ascending1b70 != 0 && GetCommand()->vf15() == 0) {
        m_ascending1b70 = 0;
    }
    if (m_descending1b74 != 0 && GetCommand()->vf17() == 0) {
        m_descending1b74 = 0;
    }
    if (m_descendingByBoth1b78 != 0 && GetCommand()->vf15() == 0) {
        m_descendingByBoth1b78 = 0;
    }
    if (mode != 2) {
        int next = m_sub11d0.m_states3f8[m_sub11d0.m_state3f0]->OnUpdate(m_seconds7c);
        if ((m_flags54 & 4) == 0 && next != 0) {
            ChangeState(next);
        } else {
            m_sub11d0.m_states3f8[m_sub11d0.m_state3f0]->OnPostUpdate(m_seconds7c);
        }
        if (!IsReplayed() && vf65() == 0) {
            if ((m_flags5c & 0x200000) != 0) {
                ApplyPull(m_seconds7c);
            } else if ((m_flags54 & 0x1000) != 0) {
                // Falls with the acceleration.
                Eva::EmVector velocity = m_velocity1a90;
                if (m_value1eac > 0.0f && m_value1eb0 > 0.0f) {
                    velocity = velocity * m_value1eb0;
                }
                Move(2, &velocity, &m_vec1aa0, m_seconds7c);
                m_velocity1a90 = m_vec1aa0 * (m_seconds7c * 60.0f) + m_velocity1a90;
                m_velocity1a90.y = MobMax(m_velocity1a90.y, -0.4f);
            } else if ((m_flags54 & 0x4000) != 0) {
                // Slides while the push decays.
                float step = m_seconds7c;
                float count = step * 60.0f;
                Eva::EmVector velocity = m_velocity1a90;
                if (count > 0.0f && m_pushDecay1ed0 != 1.0f) {
                    float left = 1.0f - std::pow(m_pushDecay1ed0, count);
                    velocity = m_push1ec0 * left / (1.0f - m_pushDecay1ed0) / count;
                }
                Move(2, &velocity, &Eva::EmMathConst::vZero, step);
                m_push1ec0 = m_push1ec0 * std::pow(m_pushDecay1ed0, count);
                m_velocity1a90 = velocity;
            }
        }
        if (!IsReplayed() && (m_flags54 & 0x30) != 0) {
            // Keeps a fighter that flies low off the ground.
            unsigned __int64 contact = MobCheckAltCancel(this) != 0 ? 0x10 : m_owned4e0 != nullptr ? m_owned4e0->m_groundFlagsb8 : 0;
            if ((contact & 0x10) == 0) {
                float height = 0.2f;
                int low = 1;
                if (m_sub1fd0.m_kind31c == 0xb) {
                    height = 0.8f;
                } else if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 1) > 1 && m_sub11d0.m_state3f0 != 0xd) {
                    low = 0;
                }
                if (low != 0 && m_velocity1a90.y <= 0.0f && !IsAboveGround(height)) {
                    Eva::EmVector pos = GetPos();
                    float least = GroundHeight() + height;
                    if (pos.y < least) {
                        pos.y = least;
                        m_pos1a70 = pos;
                        m_pos1a70.w = 1.0f;
                    }
                }
            }
        }
    }
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 2) {
        const std::vector<void*>& effects = reinterpret_cast<const std::vector<void*>&>(m_vec18a0[m_value63e4]);
        float& waited = reinterpret_cast<float&>(m_pad63ec[0]);
        if (effects.size() == 0 && m_value63e0 >= 0) {
            if (waited >= m_value63e8) {
                PlayAction(m_value63e0);
                m_value63e0 = -1;
                m_value63e4 = -1;
            } else {
                waited += seconds;
            }
        } else {
            waited = 0.0f;
        }
    }
    Func0DD890();
    if ((m_flags78 & 0x10000) != 0) {
        m_motion1cb0[5] = 0.0f;
    } else if (m_value1ce8 != 0) {
        // Leans into the way it moves.
        Eva::EmVector forward = reinterpret_cast<const Eva::EmVector&>(m_dir1cd0);
        Eva::EmVector way = m_pos1a70 - m_previousPos1a80;
        forward.y = 0.0f;
        way.y = 0.0f;
        float length = std::sqrt(forward.x * forward.x + forward.z * forward.z);
        if (length != 0.0f) {
            forward = forward * (1.0f / length);
        }
        float distance = std::sqrt(way.z * way.z + way.x * way.x);
        if (distance != 0.0f) {
            way = way * (1.0f / distance);
        }
        if (distance < 0.1f) {
            m_motion1cb0[5] = 0.0f;
            m_motion1cb0[3] = 0.0f;
        } else {
            Eva::EmVector side(way.z * forward.y - way.y * forward.z, way.x * forward.z - way.z * forward.x,
                               way.y * forward.x - way.x * forward.y, 0.0f);
            float ahead = way.x * forward.x + way.y * forward.y + way.z * forward.z;
            m_motion1cb0[5] = side.y * 3.14159265f * (1.0f / 12.0f);
            m_motion1cb0[3] = ahead * -0.26179939f;
        }
    } else {
        float turn = m_motion1cb0[1] - m_motion1cb0[0];
        float most = m_motion1cb0[6];
        m_motion1cb0[5] = turn < -most ? -most : MobMin(most, turn);
    }
    state = m_sub11d0.m_state3f0;
    if (state != 0x2b && static_cast<unsigned int>(state - 0x2c) > 1) {
        float share = m_sub11d0.m_turn380 > 0.0f ? m_sub11d0.m_turn380 : m_value1ce0;
        m_motion1cb0[0] = (m_motion1cb0[1] - m_motion1cb0[0]) * share + m_motion1cb0[0];
    }
    if (state != 0x2b && static_cast<unsigned int>(state - 0x2c) > 1) {
        float share = m_value1ce8 != 0 ? 0.25f : 0.5f;
        m_motion1cb0[2] = (m_motion1cb0[3] - m_motion1cb0[2]) * share + m_motion1cb0[2];
    }
    if (state != 0x2b && static_cast<unsigned int>(state - 0x2c) > 1) {
        if ((m_flags78 & 0x10000) != 0) {
            m_motion1cb0[4] = 0.0f;
        } else {
            m_motion1cb0[4] = (m_motion1cb0[5] - m_motion1cb0[4]) * 0.25f + m_motion1cb0[4];
        }
    }
    float& guarded = reinterpret_cast<float&>(m_sub1fd0.m_value2f4);
    if (GetCommand() != nullptr && GetCommand()->vf09() != 0) {
        guarded += rate;
    } else {
        guarded = 0.0f;
    }
    if (m_bad_status.m_relation1e8 != nullptr) {
        m_bad_status.m_relation1e8->Update(this);
    }
    if ((startFlags & 0x40) == 0) {
        m_previousPos1a80 = startPos;
    }
    if (xv2p_ProtectIsGbbMode() != 0) {
        MobQuestTalk* talk = g_mob_quest_sys != nullptr ? g_mob_quest_sys->GetTalk() : nullptr;
        if (talk != nullptr && (g_mob_battle_sys->Func155F70() != 0 || g_mob_battle_sys->IsLocalPlayer(m_index44))) {
            int idle = 0;
            switch (m_sub11d0.m_state3f0) {
            case 1:
            case 2:
            case 8:
            case 0xd:
                idle = 1;
                break;
            case 0x12:
                if (m_sub11d0.m_previousState3f4 != 0x12 && (GetSkillType() == 4 || Func0C8770() == -1)) {
                    Command* command = GetCommand();
                    if (command != nullptr && command->m_resultE10.m_bcmEntry10 != nullptr &&
                        static_cast<int>(command->m_resultE10.m_flags00) < 0) {
                        idle = 1;
                    }
                }
                break;
            }
            if (idle != 0 && talk->Func801100(this, m_index44) != 0) {
                m_flags78 |= 0x2000;
            }
            if ((GetCommand()->vf12() != 0 || GetPadButton()->IsPressed() != 0) && talk->m_choice50 >= 0) {
                talk->Func8009E0(m_index44);
            }
            if (talk->m_choice50 < 0) {
                m_flags78 &= ~0x2000u;
            }
            talk->m_choice50 = -1;
        }
        if (g_mob_battle_sys != nullptr && g_mob_battle_sys->GetLocalPlayers()->Func0928D0() != 0) {
            g_mob_battle_sys->m_subd5e0.Func1A3160(this);
        }
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44)) {
        UpdateGoalMarker(&startPos);
    }
    if (g_mob_battle_sys->GetLocalPlayers()->Func092960() != 0 || g_mob_battle_sys->GetLocalPlayers()->Func0433E0() != 0) {
        // What comes back by itself: health, ki and stamina.
        float ratio = Common::GetFrameRateRatio();
        if (MobFunc1206F0(this) != 0) {
            float heal = MobFunc1203A0(this) * ratio;
            if (vf62() == 0 && heal >= 0.0f) {
                float health = heal + m_stats0b0.m_value50;
                float most = m_stats0b0.m_factor054;
                health = health < 0.0f ? 0.0f : MobMin(most, health);
                m_stats0b0.m_value50 = health;
                if (health + m_stats0b0.m_recoverable058 > most) {
                    m_stats0b0.m_recoverable058 = most - health;
                }
            }
        }
        if (MobStateFunc1206D0(m_sub11d0.m_state3f0) != 0) {
            float ki = MobFunc1202C0(this) * ratio;
            if (ki >= 0.0f && (m_flags78 & 0x20000) == 0 && (!IsRemoteKind() || MobFunc120BD0(this) != 0)) {
                ki += m_stats0b0.m_ki05c;
                m_stats0b0.m_ki05c = ki < 0.0f ? 0.0f : MobMin(ki, m_stats0b0.m_maxKi060);
            }
        }
        if (MobStateFunc1206D0(m_sub11d0.m_state3f0) != 0 && !HasBreak()) {
            AddStamina(MobFunc120330(this) * ratio, 0);
        }
    }
    if (xv2p_ProtectIsGbbMode() != 0) {
        MobQuestChara* chara = MobFindQuestChara(this);
        if (chara != nullptr) {
            if ((chara->m_regain3e0 & 1) != 0) {
                Heal(chara->m_health3e4 * seconds);
            }
            if ((chara->m_regain3e0 & 2) != 0) {
                AddKi(chara->m_ki3e8 * seconds, 0);
            }
            if ((chara->m_regain3e0 & 4) != 0) {
                AddStamina(chara->m_stamina3ec * seconds, 0);
            }
        }
    }
    if (g_mob_mode_gate->Func0B9400() != 0) {
        m_body4d8->vf36(m_index44 + 1);
    } else {
        m_body4d8->vf37();
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func156360() == 1) {
        // The next animation of an entrance starts on the last frame of the one before.
        MobBodyAnim* anim = m_body4d8->vf104(-1);
        if (anim != nullptr && m_body4d8->vf162() == 0x28 && (reinterpret_cast<const unsigned char*>(anim)[0xa4] & 4) != 0) {
            float frame = reinterpret_cast<const float*>(anim)[0x1e];
            if (frame == static_cast<float>(reinterpret_cast<Eva::AnimationSequencer* const*>(anim)[1]->GetFrameNum()) &&
                m_sub6430.m_value138 != -1) {
                PlayAction(m_sub6430.m_value138);
                ChangeState(0);
            }
        }
    }
    if (g_mob_battle_sys != nullptr) {
        MobBattleSubD5E0& levels = g_mob_battle_sys->m_subd5e0;
        if (levels.Func1A27C0(m_index44) == 1) {
            int level = levels.Func1A1530(m_index44);
            if (m_stats0b0.m_value30c != level) {
                if (m_stats0b0.m_value30c < level) {
                    MobVfxParam param;
                    param.m_effectId00 = 0x47;
                    param.m_owner08 = &m_vfx9e0;
                    g_mob_vfx_system->Play(&param, 0, 6, 0, -1, -1);
                }
                m_stats0b0.m_value30c = level;
                if (g_mob_resources != nullptr) {
                    float ki = m_stats0b0.m_ki05c;
                    float stamina = m_stats0b0.m_hp0bc;
                    MobBattleObj4AB8* skills = MobGetBattleObj4AB8();
                    if (skills != nullptr) {
                        MobEventCast* cast = QmlIdToEventCast(skills->Func64CE0(this));
                        if (cast != nullptr) {
                            cast->vf08(1, 0);
                        }
                    }
                    m_stats0b0.m_value50 = m_stats0b0.m_factor054;
                    m_stats0b0.m_ki05c = ki;
                    if (ki > m_stats0b0.m_maxKi060) {
                        m_stats0b0.m_ki05c = m_stats0b0.m_maxKi060;
                    }
                    m_stats0b0.m_hp0bc = stamina;
                    if (stamina > m_stats0b0.m_factor0c0) {
                        m_stats0b0.m_hp0bc = m_stats0b0.m_factor0c0;
                    }
                }
            }
        }
    }
}

// 0x1400e0b80: splashes where the fighter flies low over water or towards it, at most every 10 frames.
int Mob::Func0E0B80() {
    m_sub1d04.m_splashFrames10 -= m_startFrame84;
    int splashed = 0;
    if (m_sub1d04.m_splashFrames10 >= 0) {
        return splashed;
    }
    m_sub1d04.m_splashFrames10 = 0;
    Eva::EmVector dir = m_vec1ad0;
    float reach = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z) + 1.0f;
    const Eva::EmVector& zero = Eva::EmMathConst::vZero;
    if (dir.x == zero.x && dir.y == zero.y && dir.z == zero.z && 0.0f == zero.w) {
        Eva::EmMatrix m;
        SetRotationFromAngles(&m, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
        dir.v = _mm_mul_ps(_mm_set1_ps(-1.0f), m.r[2]);
    }
    float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (length != 0.0f) {
        dir = dir * (1.0f / length);
    }
    Eva::EmVector ahead(dir.x, 0.0f, dir.z, 1.0f);
    MobRayHit hit;
    if (g_mob_battle_sys == nullptr || g_mob_battle_sys->GetGoal() == nullptr) {
        return 0;
    }
    if (static_cast<int>(g_mob_stage_effects.size()) <= 0 || g_mob_stage_effects[0] == nullptr ||
        g_mob_stage_effects[0]->m_work70 == nullptr) {
        return 0;
    }
    Eva::EmVector to = m_pos1a70 - Eva::EmMathConst::vY * 1.0f + ahead * reach * 2.0f;
    Eva::EmVector from = m_pos1a70 + ahead * reach * 2.0f + Eva::EmMathConst::vY * 0.3f;
    Eva::EmVector pos;
    if (!(MobCastRay(&from, &to, 0x1f, &pos, &dir, &hit) != 0 && hit.m_bodies28[1].m_surface0c == 3)) {
        from = m_pos1a70 + dir * reach * 5.0f;
        if (MobCastRay(&m_pos1a70, &from, 0x1f, &pos, &dir, &hit) == 0 || hit.GetSurface() != 3) {
            m_sub1d04.m_splashed14 = 0;
            return splashed;
        }
    }
    MobVfxParam param;
    param.m_effectId00 = m_sub1fd0.m_kind31c == 0xc ? 0x1b : 0x17;
    if (m_sub1d04.m_splashed14 != 0) {
        ++param.m_effectId00;
    }
    param.m_owner08 = &m_vfx9e0;
    param.m_pos10 = pos;
    param.m_dir20 = Eva::EmVector(-dir.x, -dir.y, -dir.z, -dir.w);
    g_mob_vfx_system->Play(&param, 0, 0, 0, -1, -1);
    m_sub1d04.m_splashFrames10 = 10 << 16;
    splashed = 1;
    m_sub1d04.m_splashed14 = 1;
    return splashed;
}

// 0x1400c0d40: stamina that comes back; the skill GKS adds to the rate.
void Mob::AddStamina(float amount, int notify) {
    if (amount < 0.0f) {
        return;
    }
    float bonus = 0.0f;
    const char* skill = reinterpret_cast<const char*>(m_obj3f0);
    if (skill != nullptr && amount >= 1.1f) {
        for (unsigned int i = 0; i < 1; ++i) {
            if (std::strcmp(skill + 4, g_mob_stamina_skills[i]) == 0) {
                bonus = 0.375f;
            }
        }
    }
    m_stats0b0.m_hp0bc = MobMin((bonus + m_stats0b0.m_factor0c4) * amount + m_stats0b0.m_hp0bc, m_stats0b0.m_factor0c0);
}

// 0x1400c8590: the BAC entry an action plays: on the ground, in the air or with a target.
int Mob::Func0C8590(const MobActionRef* action) {
    int id = action->m_bacId20;
    if (action->m_airBacId2a >= 0 && IsAirborne(action)) {
        id = action->m_airBacId2a;
    }
    if (action->m_targetBacId2c >= 0 && m_sub1fd0.GetTarget() != nullptr) {
        id = action->m_targetBacId2c;
    }
    if (action->m_perBody2e == 1) {
        MobBodyActions* actions = g_mob_chara_db->GetBodyActions();
        if (actions != nullptr) {
            return actions->Find(static_cast<int>(m_snapshot400.m_framec0), MobFunc0C90D0(&m_stats0b0)) + id;
        }
    }
    return id;
}

// 0x1400dd360: starts or ends effect 0x29 of the local fighter as the scene allows.
void Mob::Func0DD360(float seconds) {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys->Func156190() == 0 && sys->Func155F80() == 0) {
        if (g_mob_battle_sys == nullptr || !g_mob_battle_sys->IsLocalPlayer(m_index44)) {
            return;
        }
    }
    if (m_value66d4 == 0) {
        return;
    }
    int stop = 1;
    do {
        if (sys->Func156190() != 0 && (g_mob_battle_sys == nullptr || !g_mob_battle_sys->IsLocalPlayer(m_index44))) {
            break;
        }
        if (xv2p_ProtectIsGbbMode() != 0) {
            MobQuestSys* quest = g_mob_quest_sys;
            if (quest != nullptr) {
                const int* scene = reinterpret_cast<const int* const&>(quest->m_pad910[0]);
                if (scene != nullptr && scene[2] != 0) {
                    break;
                }
                MobVfxSystem* vfx = g_mob_vfx_system;
                if (IsLocalPlayer() != 0 && quest->Func0D03B0() != 0 && vfx->Func963B70(&m_vfx9e0, 0xf1, 0, 6, -1) != 0) {
                    break;
                }
                if (IsLocalPlayer() != 0) {
                    if (vfx->Func963B00(quest->GetOwner958(), 0, 0, -1) != 0) {
                        break;
                    }
                    if (vfx->Func963B00(quest->GetOwner958(), 0, 6, -1) != 0) {
                        break;
                    }
                }
            }
        }
        MobBattleObj4A80* scene = sys->m_obj4a80;
        if (scene != nullptr && scene->m_kind34 == 1 && scene->Func182870() == 0) {
            break;
        }
        if (sys->m_value6f28 != 0 || MobFunc120630(this) != 0) {
            break;
        }
        if (sys->Func155F80() != 0) {
            // Only the first of the fighters that are played here shows it.
            int i = 0;
            for (; i < 6; ++i) {
                if (i < m_index44) {
                    Mob* mob = sys->GetMob(i);
                    if (mob != nullptr && static_cast<unsigned int>(mob->GetControlKind()) <= 1 &&
                        (mob->GetControlKind() & ~2) == 0 && mob->m_value66d4 != 0) {
                        break;
                    }
                }
            }
            if (i < 6) {
                break;
            }
        }
        stop = 0;
    } while (0);
    SetEffect29(stop, 0);
}

// 0x1400dd5a0: tells the other machines when the fighter lost its owner or aims at somebody elsewhere, 1 if it did.
int Mob::Func0DD5A0() {
    if (g_mob_network->Func1FDA40() == 0 || (g_mob_quest_sys->m_pad000[0xc8] & 0xc4) != 0) {
        return 0;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys->m_value6f28 == 1) {
        return 0;
    }
    int sent = 0;
    int (Mob::*checks[2])() = {&Mob::IsOwnerLost, &Mob::IsTargetElsewhere};
    for (unsigned int i = 0; i < 2; ++i) {
        if ((this->*checks[i])() == 1) {
            switch (i) {
            case 1:
                if (sys->Func156590() == 0 && sys->GetLocalPlayers()->Func092800() == 0) {
                    Mob* mob = g_mob_battle_sys->GetMob(g_mob_network->m_session50);
                    Mob* target = m_sub1fd0.GetTarget();
                    if (mob != nullptr && target != nullptr) {
                        int own = m_index44;
                        int other = target->m_index44;
                        MobOwnerNews* news = g_mob_owner_news;
                        news->Send(other, mob->GetQuestCastValue(), own, 1, 1);
                        sent = 1;
                    }
                }
                break;
            case 0: {
                Mob* mob = nullptr;
                if (static_cast<unsigned int>(m_slot27cc) < 14) {
                    mob = g_mob_battle_sys->m_mobs3a58[m_slot27cc];
                }
                if (mob != nullptr) {
                    if (g_mob_battle_sys->Func155D50() != 0) {
                        sys->Func1535C0(this);
                    } else if (sys->IsGbbMode() != 0) {
                        if (g_mob_network->m_isHost54 != 0) {
                            MobQuestSys* quest = g_mob_quest_sys;
                            if (quest->Func80DBA0(GetQuestCastValue()) != -1) {
                                int own = m_index44;
                                quest = g_mob_quest_sys;
                                MobOwnerNews* news = g_mob_owner_news;
                                int cast = mob->GetQuestCastValue();
                                news->Send(quest->Func80DBA0(GetQuestCastValue()), cast, own, 1, 0);
                            }
                        }
                    } else {
                        int own = m_index44;
                        int session = g_mob_network->m_session50;
                        MobOwnerNews* news = g_mob_owner_news;
                        news->Send(session, mob->GetQuestCastValue(), own, 1, 0);
                    }
                    sys->GetStageGates()->Func14EB00(m_index44, m_index44);
                    sent = 1;
                }
                break;
            }
            }
            break;
        }
    }
    return sent;
}

// 0x1400dd890: plays the action that follows once a hit object is near enough and in front.
void Mob::Func0DD890() {
    if (static_cast<unsigned int>(GetControlKind()) > 1 || m_sub1a58.m_begin == m_sub1a58.m_end) {
        return;
    }
    for (int slot = 0; slot < 9; ++slot) {
        std::vector<MobHitObject*>& objects = reinterpret_cast<std::vector<MobHitObject*>&>(m_vec18a0[slot]);
        for (std::vector<MobHitObject*>::iterator it = objects.begin(); it != objects.end(); ++it) {
            MobHitObject* object = *it;
            if (object == nullptr || object->vf14() != 1) {
                continue;
            }
            std::vector<MobFollowUp>& links = reinterpret_cast<std::vector<MobFollowUp>&>(m_sub1a58);
            std::vector<MobFollowUp>::iterator link = links.begin();
            while (link != links.end()) {
                const MobFollowUpData* data = link->m_data08;
                int close = 0;
                switch (data->m_kind08) {
                case 0:
                    close = 1;
                    break;
                case 1:
                    if (object->vf30() == data->m_group13 && object->vf31() == data->m_id14) {
                        close = 1;
                    }
                    break;
                }
                if (close != 0) {
                    MobBody* body = m_body4d8;
                    Eva::EmVector bone;
                    body->vf66(&bone, link->m_data08->m_bone10);
                    const Eva::EmVector* place = object->vf11();
                    Eva::EmVector way = bone - *place;
                    if (std::sqrt(way.x * way.x + way.y * way.y + way.z * way.z) <= link->m_data08->m_distance18) {
                        Eva::EmQuat turn = body->vf68(link->m_data08->m_bone10);
                        Eva::EmQuat back;
                        back.v = _mm_setr_ps(-turn.x, -turn.y, -turn.z, turn.w);
                        Eva::EmQuat front;
                        front.v = _mm_setr_ps(g_mob_forward[0], g_mob_forward[1], g_mob_forward[2], 0.0f);
                        Eva::EmQuat first = turn;
                        front = *MultiplyQuat(&first, &front);
                        front = *MultiplyQuat(&front, &back);
                        float angle = link->m_data08->m_angle1c;
                        if (angle < 0.0f) {
                            front.v = _mm_mul_ps(front.v, _mm_set1_ps(-1.0f));
                        }
                        way = *place - bone;
                        float length = std::sqrt(way.x * way.x + way.y * way.y + way.z * way.z);
                        if (length != 0.0f) {
                            way = way * (1.0f / length);
                        }
                        float dot = front.x * way.x + front.y * way.y + front.z * way.z;
                        dot = dot < -1.0f ? -1.0f : MobMin(dot, 1.0f);
                        if (std::acos(dot) * 57.29578f <= std::fabs(angle)) {
                            int base = reinterpret_cast<const MobAction&>(m_sub11d0).GetCurrentBacBaseId();
                            PlayAction(link->m_data08->m_bacId0c + base);
                            return;
                        }
                    }
                }
                if (link->m_once00 == 1) {
                    link = links.erase(link);
                } else {
                    ++link;
                }
            }
        }
    }
}

// 0x1400e7460: starts state 0x3f against another fighter.
void Mob::Func0E7460(Mob* other, int hold, int arg, int keep) {
    if (m_sub11d0.m_state3f0 == 0x3f || other == nullptr) {
        return;
    }
    if ((m_flags54 & 0x40000) == 0 && hold == 0) {
        other->Func0D9390(this, arg);
    } else {
        other->m_flags60 |= 0x100000;
    }
    if (keep != 0) {
        m_flags60 |= 0x40000;
        return;
    }
    ChangeState(0x3f);
    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
        MobBattleObj4AB8* skills = MobGetBattleObj4AB8();
        if (skills != nullptr) {
            skills->Func65F50(this, other);
        }
    }
}

// 0x1400ea5a0: the ki and stamina of the frame.
void Mob::Func0EA5A0(float frames) {
    if (IsRemoteKind() || frames <= 0.0f) {
        return;
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func155EC0() != 0) {
        return;
    }
    float mostKi = m_stats0b0.m_maxKi060;
    if (MobFunc279B00(this) != 0) {
        mostKi += MobFunc279940(2);
    }
    float ki = m_stats0b0.m_ki05c;
    m_stats0b0.m_ki05c = ki < 0.0f ? 0.0f : MobMin(ki, mostKi);
    if (m_mode40 == 3) {
        Func0BB400();
    }
    if (!HasBreak()) {
        int regains = 1;
        if ((m_stats0b0.m_flags00 & 0x20) == 0) {
            switch (m_sub1fd0.m_kind31c) {
            case 4:
            case 5:
            case 6:
            case 0xc:
            case 0xe:
            case 0x14:
            case 0x15:
            case 0x1b:
                regains = 0;
                break;
            }
        }
        int state = m_sub11d0.m_state3f0;
        if (state == 8) {
            switch (m_sub11d0.m_bacId0b8) {
            case 0xd:
            case 0xe:
            case 0xf:
            case 0x10:
            case 0x11:
            case 0x12:
            case 0x13:
            case 0x14:
            case 0x2c4:
            case 0x2c7:
            case 0x2ca:
            case 0x2cd:
                break;
            default:
                regains = 0;
                break;
            }
        }
        regains = state != 0xb ? regains : 0;
        regains = state != 0x12 ? regains : 0;
        regains = state != 0x33 ? regains : 0;
        if (regains != 0 && MobStateFunc120830(state) != 0) {
            float gain = m_stats0b0.m_factor0c4;
            int bacId = m_sub11d0.m_bacId0b8;
            int idle = IsIdleAction(bacId, this);
            if (idle == 0) {
                switch (bacId) {
                case 0xd3:
                case 0xd4:
                case 0xe0:
                case 0xe1:
                case 0x1c2:
                case 0x1c3:
                    idle = 1;
                    break;
                }
            }
            if (idle != 0) {
                gain = (m_flags54 & 0x30) != 0 ? m_stats0b0.m_factor0c8 : m_stats0b0.m_factor0cc;
            }
            float most = m_stats0b0.m_factor0c0;
            gain = MobMax(gain, 0.0f) * frames;
            if (MobFunc279B00(this) != 0) {
                most += MobFunc279940(3);
            }
            m_stats0b0.m_hp0bc = MobMin(gain + m_stats0b0.m_hp0bc, most);
        }
        if (m_sub1fd0.m_track300 != 0) {
            m_stats0b0.m_hp0bc = m_stats0b0.m_factor0c0 - m_sub1fd0.m_damage304;
            m_sub1fd0.m_track300 = 0;
            m_sub1fd0.m_damage304 = 0.0f;
        }
    } else {
        // The gauge fills up again while the stamina break runs out.
        float total = m_sub1fd0.m_breakTotal2fc;
        float raw = total != 0.0f ? m_sub1fd0.m_breakTime2f8 / total : 0.0f;
        float share = raw < 0.0f ? 0.0f : MobMin(raw, 1.0f);
        if (m_mode40 == 1) {
            float most = GetVal6728();
            float value = (1.0f - share) * most;
            const_cast<float&>(reinterpret_cast<const float&>(reinterpret_cast<const unsigned char*>(this)[0x672c])) =
                value < 0.0f ? 0.0f : MobMin(most, value);
        } else if (m_mode40 != 2) {
            float most = m_stats0b0.m_factor0c0;
            float value = (1.0f - share) * most;
            m_stats0b0.m_hp0bc = value < 0.0f ? 0.0f : MobMin(most, value);
        }
    }
    float& left = reinterpret_cast<float&>(m_stats0b0.m_unknown0a8[1]);
    left = MobMax(left - m_stats0b0.m_factor0b8 * frames, 0.0f);
}

// 0x1400eaa10: ends a transformation that ran out of stamina or ki, or goes on to the next one.
void Mob::Func0EAA10(float frames) {
    if ((m_stats0b0.m_flags00 & 0x20) != 0 || (m_stats0b0.m_flags00 & 0x10) == 0) {
        return;
    }
    Common::PortraitManager* manager = Common::PortraitManager::GetInstancePtr();
    if (manager != nullptr && manager->IsInitialized()) {
        for (int i = 0; i < 4; ++i) {
            unsigned int ids[3] = {m_portrait9a4[i], m_portrait9b4[i], m_portrait9c4[i]};
            for (unsigned int j = 0; j < 3; ++j) {
                if (ids[j] != 0xffffffff && !manager->IsPortraitRendered(ids[j])) {
                    return;
                }
            }
        }
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && (sys->Func156500() != 0 || sys->Func156190() != 0) && g_mob_training != nullptr &&
        g_mob_training->Func278550(m_index44) != 0) {
        return;
    }
    int next = -1;
    int revert = 0;
    int endsInBreak = 0;
    int endsWhenDown = 0;
    int endsInState2e = 0;
    int timed = 0;
    if (!IsRemoteKind()) {
        if (GetSkillType() == 5) {
            return;
        }
        int busy = 0;
        switch (m_sub11d0.m_state3f0) {
        case 1:
        case 2:
        case 0xd:
            revert = (m_flags58 & 0x8010000) != 0;
            break;
        case 0x18:
        case 0x33:
        case 0x34:
            busy = 1;
            break;
        case 0x30:
        case 0x31:
        case 0x51:
            revert = 1;
            break;
        }
        int usesStamina = 0;
        switch (m_sub1fd0.m_kind31c) {
        case 0xb:
            endsInBreak = 1;
            endsWhenDown = 1;
            endsInState2e = 1;
            break;
        case 0xc:
            if (busy != 0) {
                return;
            }
            endsInBreak = 1;
            endsWhenDown = 1;
            usesStamina = 1;
            if (m_body4d8 != nullptr && m_body4d8->vf155() == m_stats0b0.m_bodyPartSet14) {
                revert = 1;
            }
            break;
        case 0xe:
            if (busy != 0) {
                return;
            }
            endsInBreak = 1;
            usesStamina = 1;
            break;
        case 4:
        case 5:
        case 6:
        case 0x14:
        case 0x15:
        case 0x1b:
            usesStamina = 1;
            break;
        case 0x1e: {
            const MobStatsB0::SkillData* skill;
            if (g_mob_files->Func113D60(1) == nullptr || (skill = m_stats0b0.GetSkills()[8].m_data00) == nullptr ||
                std::strcmp(static_cast<const char*>(static_cast<const void*>(skill)), s_skill_mgq) != 0) {
                endsInBreak = 1;
            }
            break;
        }
        case 0x28:
            timed = 1;
            next = 0x27;
            break;
        case 0x18:
        case 0x19:
            if (m_stats0b0.m_ki05c <= 0.0f) {
                revert = 1;
            }
            break;
        }
        if (usesStamina != 0 && m_stats0b0.m_hp0bc <= 0.0f) {
            if (Func0CFFE0() == 0) {
                int hard = MobStateFunc120650(m_sub11d0.m_state3f0);
                if (hard == 0) {
                    int state = m_sub11d0.m_state3f0;
                    hard = state == 0x33 || state == 0x34 || state == 0x41 || state == 0x48 || state == 0x49 || state == 0x4a ||
                           state == 0x4b || state == 0x4c || state == 0x4d;
                }
                if (hard != 0) {
                    StartStaminaBreak(-1.0f, 0);
                } else {
                    m_flags60 |= 0x10000;
                    if (m_sub1fd0.m_kind31c == 0x1b) {
                        m_flags60 |= 2;
                    }
                    ChangeState(0x16);
                    m_flags60 &= 0xfffefffd;
                }
            }
            revert = 1;
        }
        if (endsInBreak != 0 && Func0CFFE0() != 0) {
            revert = 1;
        }
        if (endsWhenDown != 0 && MobStateFunc120650(m_sub11d0.m_state3f0) != 0) {
            revert = 1;
        }
        if (endsInState2e != 0 && m_sub11d0.m_state3f0 == 0x2e) {
            revert = 1;
        }
        if ((g_mob_battle_sys == nullptr || xv2p_ProtectIsGbbMode() == 0) && (m_flags68 & 0x20) != 0) {
            revert = 1;
        }
        if (timed != 0 && g_mob_battle_sys != nullptr && g_mob_battle_sys->m_value6f28 == 0 && m_sub1fd0.m_value324 > 0) {
            m_sub1fd0.m_value324 -= static_cast<int>(frames * 65536.0f);
            if (m_sub1fd0.m_value324 <= 0) {
                m_sub1fd0.m_value324 = 0;
                revert = 1;
            }
        }
    }
    if (m_stats0b0.m_value33c == 1 || (next >= 0 && revert != 0)) {
        if (m_stats0b0.m_value33c != 0) {
            next = 0x27;
            m_stats0b0.m_value33c = 0;
        }
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[8].m_data00;
        if (skill != nullptr) {
            int partSet = skill->m_partSet40;
            if (partSet > -1) {
                partSet += next - skill->m_firstKind3a;
            }
            StartForm(partSet, 1, next, 0, 0, 1, 0.0f);
            revert = 0;
        }
    }
    if (m_stats0b0.m_factor0d8 == 0.0f || revert != 0) {
        int kind = m_sub1fd0.m_kind31c;
        m_stats0b0.m_factor0d8 = -1.0f;
        RevertForm(1, 0);
        SetDefaultBody(0);
        if (m_sub11d0.m_state3f0 == 8) {
            m_vfx9e0.m_obj20->Func102800();
            m_vfx9e0.m_obj20->Func1028A0();
        } else if ((m_stats0b0.m_flags00 & 0x10) != 0 || m_vfx9e0.m_obj20->m_value0c >= 0) {
            m_vfx9e0.m_obj20->Func102950();
            m_vfx9e0.m_obj20->Func102810();
        }
        if (kind == 0xb && (endsWhenDown != 0 || endsInState2e != 0) && m_state4e8 != nullptr) {
            m_state4e8->Func1F78D0();
        }
    }
}

// 0x1400eb1c0: takes the hit stop off the frames and shakes the body meanwhile.
float Mob::Func0EB1C0(float frames) {
    if (m_value1ea8 <= 0.0f) {
        m_flags54 &= ~0x2000u;
        return frames;
    }
    if (m_sub11d0.m_value0d0 != -1) {
        m_value1ea8 -= frames;
    } else if (frames > 1.0f && m_value1ea8 > 1.0f) {
        m_value1ea8 -= frames - 1.0f;
    }
    if ((m_flags54 & 0x8000) != 0) {
        Eva::EmVector offset = *m_body4d8->vf78();
        if (offset.x * offset.x + offset.y * offset.y + offset.z * offset.z == 0.0f) {
            Eva::EmVector dir = m_velocity1a90;
            if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z == 0.0f) {
                dir = m_hitDir1d70;
            }
            float length = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (length != 0.0f) {
                dir = dir * (1.0f / length);
            }
            dir = dir * ((MobMin(m_value1ea8 * (1.0f / 60.0f), 1.0f) + 1.0f) * 0.05f);
            m_body4d8->vf77(&dir);
        } else {
            offset = offset * -0.9f;
            m_body4d8->vf77(&offset);
        }
    }
    m_flags54 |= 0x2000;
    if (Common::IsRenderRate60() == 0 && m_value1ea8 < 0.0f) {
        m_flags54 &= ~0x2000u;
        frames = -m_value1ea8;
    }
    return frames;
}

// 0x1400eb3b0: fills the gauge of a defeated fighter while others stand by it.
void Mob::Func0EB3B0(float frames) {
    MobBattleSys* sys = g_mob_battle_sys;
    Mob* local = sys->GetLocalMob();
    if (sys->GetMode80() == 1 && (g_mob_quest_sys->Func80F310(m_index44) == 0 ||
                                  (local != nullptr && sys->Func156210(local->m_index44, m_index44) == 0))) {
        Func0E5F30(0);
        return;
    }
    if (sys->Func155F80() != 0 || sys->Func156200() != 0 || sys->Func155E70() != 0 || sys->Func1564F0() != 0) {
        return;
    }
    if (xv2p_ProtectIsGbbMode() != 0 && MobQuestPermits(0xd) != 0 && MobQuestFunc818900(this, 0) == 1) {
        Func0E5F30(0);
        return;
    }
    if (xv2p_ProtectIsGbbMode() != 0 && sys->Func155F70() != 0) {
        Func0E5F30(0);
        return;
    }
    if (sys->Func156360() != 0) {
        return;
    }
    if (static_cast<unsigned int>(m_sub1fd0.m_kind31c - 0xb) <= 1) {
        Func0E5F30(0);
        return;
    }
    MobVfxSystem* vfx = g_mob_vfx_system;
    int off = 0;
    int effect = 0;
    int& shown = m_sub1fd0.m_value348;
    int& phase = m_sub1fd0.m_value34c;
    if (vf62() != 0 && m_sub11d0.m_state3f0 == 0xf) {
        // 0x19 while nobody helps, 0x1a while the gauge fills.
        if (phase == 0) {
            effect = 0x1a;
            shown = effect;
            if (m_sub1fd0.m_stamina338 == 0.0f && m_sub1fd0.m_stamina33c == 0.0f) {
                effect = 0x19;
                shown = effect;
            }
            phase = 1;
        } else if (phase == 1) {
            if (shown == 0x19) {
                if (m_sub1fd0.m_stamina338 != m_sub1fd0.m_stamina33c) {
                    effect = 0x1a;
                    shown = effect;
                }
            } else if (shown == 0x1a) {
                if (m_sub1fd0.m_stamina338 == m_sub1fd0.m_stamina33c) {
                    effect = 0x19;
                    shown = effect;
                }
            }
        }
    } else if (phase != 0) {
        off = 1;
        shown = 0x19;
        phase = 0;
        effect = 0x19;
    }
    if (effect != 0) {
        int other = 0x19 + (effect == 0x19);
        if (local != nullptr && sys->Func156480(local->m_index44, m_index44) != 0) {
            float size = reinterpret_cast<const float&>(local->m_stats0b0.m_unknown0f4);
            MobVfxParam param;
            param.m_effectId00 = effect;
            param.m_owner08 = &m_vfx9e0;
            param.m_scale40 = Eva::EmVector(size, size, size, 1.0f);
            vfx->Play(&param, 0, 0, off, -1, -1);
            param.m_effectId00 = other;
            vfx->Play(&param, 0, 0, 1, -1, -1);
        }
        if (off != 0) {
            shown = 0;
        }
    }
    if ((IsRemoteKind() && vf62() == 0) || vf62() == 0) {
        Func0E5F30(0);
        return;
    }
    float gained = 0.0f;
    std::vector<int> helpers;
    helpers.reserve(14);
    for (int i = 0; i < 14; ++i) {
        MobBattleSys* battle = g_mob_battle_sys;
        Mob* mob = battle != nullptr ? battle->GetMob(i) : nullptr;
        if (mob == nullptr || mob->m_sub11d0.m_state3f0 == 0x30 || mob->m_sub11d0.m_state3f0 == 0x51 || mob->vf65() != 0) {
            continue;
        }
        if (this == mob && (mob->m_flags58 & 8) == 0) {
            continue;
        }
        float scale = 1.0f;
        if (this == mob) {
            MobBattleObj4AB8* skills = MobGetBattleObj4AB8();
            if (skills != nullptr) {
                skills->Func64DB0(this, &scale);
            }
        } else {
            if (battle->Func156480(m_index44, mob->m_index44) == 0) {
                continue;
            }
            Eva::EmVector way = m_pos1a70 - mob->m_pos1a70;
            if (way.x * way.x + way.y * way.y + way.z * way.z > reinterpret_cast<const float&>(mob->m_stats0b0.m_unknown0f4)) {
                continue;
            }
            if (mob->m_sub1fd0.GetTarget() != this) {
                continue;
            }
        }
        float gain = scale * mob->m_stats0b0.m_factor0f0;
        gained += gain;
        MobBattleObj4AB8* skills = MobGetBattleObj4AB8();
        if (skills != nullptr) {
            int id = skills->Func64CE0(mob);
            if (id >= 0) {
                helpers.push_back(id);
            }
        }
        g_14157f958->Func7FAC50(mob->m_sub1fd0.m_event_id330, gain);
        g_mob_battle_stats->Func179560(mob->m_index44, gain);
    }
    if (IsRemoteKind()) {
        return;
    }
    float most = GetBoostedFactor();
    m_sub1fd0.m_value344 = gained > 0.0f;
    m_sub1fd0.m_stamina33c = m_sub1fd0.m_stamina338;
    std::vector<int>& last = reinterpret_cast<std::vector<int>&>(m_sub2328);
    last.swap(helpers);
    if (m_sub1fd0.m_reviveSlot350 >= 0) {
        last.push_back(m_sub1fd0.m_reviveSlot350);
    }
    m_sub1fd0.m_stamina338 += gained * frames;
    if (m_sub1fd0.m_stamina338 >= most) {
        m_sub1fd0.m_stamina338 = most;
        m_sub1fd0.m_value340 = 1;
    }
}

// 0x1400ebad0: asks for help while the fighter is down, and gives it to the one it asked for.
void Mob::Func0EBAD0(float seconds) {
    short& request = reinterpret_cast<short&>(m_sub2328.m_pad10[8]);
    float& left = reinterpret_cast<float&>(m_sub2328.m_pad10[12]);
    if (vf62() == 0) {
        left = 0.0f;
        request = -1;
        return;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr) {
        if (xv2p_ProtectIsGbbMode() != 0) {
            MobQuestChara* chara = MobFindQuestChara(this);
            if (chara != nullptr) {
                switch (GetControlKind()) {
                case 1:
                case 3:
                    if (chara->m_state2dc == 2) {
                        left = 0.0f;
                        request = -1;
                        return;
                    }
                    break;
                }
            }
            if (sys->Func155F70() != 0) {
                left = 0.0f;
                request = -1;
                return;
            }
        }
        if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func156360() != 0) {
            return;
        }
    }
    if (request >= 0) {
        // Three digits: who gets it, who gives it and what.
        int code = request;
        short taker = static_cast<short>(code / 100);
        if (static_cast<unsigned short>(taker) > 13) {
            return;
        }
        short giver = static_cast<short>((code - taker * 100) / 10);
        GiveSupport(giver, taker, code - (giver + taker * 10) * 10);
    } else {
        Mob* target = m_sub1fd0.GetTarget();
        if (target != nullptr) {
            unsigned short taker = static_cast<unsigned short>(target->m_index44);
            unsigned short giver = static_cast<unsigned short>(m_index44);
            unsigned short kind = static_cast<unsigned short>(reinterpret_cast<const int*>(&m_stats0b0)[0x5c]);
            unsigned short code = static_cast<unsigned short>((taker * 10 + giver) * 10 + kind);
            if (taker > 9 || giver > 9 || kind > 9) {
                return;
            }
            const unsigned char* pad = m_state4e8 != nullptr ? static_cast<const unsigned char*>(m_state4e8->m_padd48) : nullptr;
            if ((*reinterpret_cast<MobSupportButton* const*>(pad + 0x10))->IsPressed() != 0) {
                left = g_mob_support_time;
                request = code;
            }
            switch (GetControlKind()) {
            case 1:
            case 3:
                if (m_bad_status.m_hook1f0 != nullptr && m_bad_status.m_hook1f0->Func06FA10(4) != 0) {
                    left = g_mob_support_time;
                    request = code;
                }
                break;
            }
        }
    }
    left -= seconds;
    if (left <= 0.0f) {
        left = 0.0f;
        request = -1;
    }
}

// 0x1400bb400: health that comes back after a break ends, in step with the frames left.
void Mob::Func0BB400() {
    MobRegain& regain = *reinterpret_cast<MobRegain*>(reinterpret_cast<unsigned char*>(this) + 0x66e0);
    if (regain.m_active38 == 0) {
        return;
    }
    float raw = regain.m_total40 != 0.0f ? regain.m_left3c / regain.m_total40 : 0.0f;
    float share = raw < 0.0f ? 0.0f : MobMin(raw, 1.0f);
    float most = regain.m_most00;
    float value = (1.0f - share) * most;
    regain.m_value04 = value < 0.0f ? 0.0f : MobMin(most, value);
    if (regain.m_left3c <= 0.0f) {
        regain.m_active38 = 0;
    }
}

// 0x1400c2b10: gives the fighter its model, animations, commands and skills.
void Mob::SetCharacterFiles(MobCharacterFiles* files) {
    if (files == nullptr) {
        return;
    }
    if (m_body4d8 != nullptr) {
        m_body4d8->vf00(files->m_bcs00);
    } else {
        const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
        Eva::EmMatrix place;
        place.r[0] = identity.r[0];
        place.r[1] = identity.r[1];
        place.r[2] = identity.r[2];
        place.r[3] = m_pos1a70.v;
        m_body4d8 = reinterpret_cast<MobBody*>(new (nullptr, -1, nullptr) Common::Chara(reinterpret_cast<Common::CharaUnk30*>(files->m_bcs00), place, 1, 0));
    }
    if (m_body4d8 != nullptr) {
        Common::CharaWorldOwner* world = static_cast<int>(Common::g_chara_worlds.size()) > 0 ? Common::g_chara_worlds[0] : nullptr;
        m_body4d8->vf34(world != nullptr ? *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(world) + 0x70) : nullptr);
        m_body4d8->vf23();
    }
    const Eva::EAN_HEADER* animations = files->Func113D60(3);
    if (animations != nullptr) {
        if (m_sequencer548 != nullptr) {
            delete m_sequencer548;
            m_sequencer548 = nullptr;
        }
        m_sequencer548 = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
    }
    animations = files->Func113D60(0);
    if (animations != nullptr) {
        if (m_sequencer598 != nullptr) {
            delete m_sequencer598;
            m_sequencer598 = nullptr;
        }
        m_sequencer598 = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
    }
    animations = files->Func113D60(1);
    if (animations != nullptr) {
        if (m_sequencer5a0 != nullptr) {
            delete m_sequencer5a0;
            m_sequencer5a0 = nullptr;
        }
        m_sequencer5a0 = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
    }
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func156360() != 0) {
        animations = files->Func113D60(2);
        if (animations != nullptr) {
            if (m_sequencer5a8 != nullptr) {
                delete m_sequencer5a8;
                m_sequencer5a8 = nullptr;
            }
            m_sequencer5a8 = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
        }
    }
    for (int i = 0; i < 14; ++i) {
        void* actions = files->Func113D40(i);
        if (actions != nullptr) {
            m_sub11d0.m_sets28[i] = actions;
        }
    }
    const MobCommandTable* commands = files->Func113D80(0);
    if (commands != nullptr && m_state4e8 != nullptr) {
        reinterpret_cast<Command*>(m_state4e8)->SetBaseBcm(reinterpret_cast<BcmFile*>(const_cast<MobCommandTable*>(commands)));
    }
    for (int i = 0; i < 11; ++i) {
        void* file = files->Func113D90(i);
        switch (i) {
        case 0:
            m_files4f0[0] = file;
            break;
        case 1:
            m_files4f0[1] = file;
            break;
        default:
            if (static_cast<unsigned int>(i - 2) <= 8) {
                m_skillFiles500[i - 2] = file;
            }
            break;
        }
    }
    void* skin = files->Func113D20();
    if (skin != nullptr && m_bad_status.m_hook1f0 != nullptr) {
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys == nullptr || (sys->Func156500() == 0 && sys->Func156190() == 0)) {
            m_bad_status.m_hook1f0->Func0700C0(skin);
        }
    }
    void* extra = files->Func113DB0();
    if (extra != nullptr) {
        m_sub11d0.m_set98 = extra;
    }
    void* shape = files->Func113D70();
    if (shape != nullptr) {
        m_body4d8->vf123(0, shape);
    }
    if (files->m_bcs00 != nullptr) {
        m_stats0b0.m_model0c = files->m_bcs00->m_modeld0;
    }
    m_files4d0 = files;
}

// 0x1400d3250: puts another fighter into its transformation of a step from 1 to 3.
void Mob::Func0D3250(Mob* mob, int kind, int form) {
    mob->m_body4d8->vf30();
    if ((m_stats0b0.m_flags00 & 1) != 0 || kind == 1) {
        return;
    }
    int step = form - 1;
    if (static_cast<unsigned int>(step) > 2) {
        return;
    }
    if ((m_stats0b0.m_flags00 & 0x90) == 0x90) {
        mob->RevertForm(0, 0);
    }
    int partSet = 0;
    const MobStatsB0::SkillData* skill = mob->m_stats0b0.GetSkills()[8].m_data00;
    if (skill != nullptr) {
        if ((skill->m_flags58 & 4) != 0) {
            int count = skill->m_count3c;
            int first = skill->m_firstKind3a;
            const short* partSets = skill->GetPartSets();
            for (__int64 i = 0; i < count; ++i, ++first, ++partSets) {
                if (MobFormStep(first) == form && *partSets >= 0) {
                    partSet = 1;
                    break;
                }
            }
        } else {
            int base = skill->m_partSet40;
            int first = skill->m_firstKind3a;
            if (base >= 0 && first >= 0) {
                int count = skill->m_count3c;
                for (int i = 0; i < count; ++i) {
                    if (MobFormStep(i + first) == form) {
                        partSet = i + base;
                        break;
                    }
                }
            }
        }
    }
    if (partSet > 0) {
        const MobStatsB0::SkillData* data = mob->m_stats0b0.GetSkills()[8].m_data00;
        if (data != nullptr && (data->m_flags58 & 4) != 0) {
            mob->StartForm(-1, 0, data->m_firstKind3a + step, 1, step, 0, 0.0f);
            return;
        }
    } else {
        int id = mob->Func0D0A10(mob, 8, step, 1);
        if (id <= 0) {
            id = mob->Func0D0A10(mob, 4, 0, 1);
            if (id <= 0) {
                id = mob->Func0D0A10(mob, 5, 0, 1);
            }
        }
        switch (form) {
        case 1:
            if (id < 0x64) {
                return;
            }
            partSet = 0x64;
            break;
        case 2:
            if (static_cast<unsigned int>(id - 0x65) > 1) {
                return;
            }
            partSet = 0x65;
            break;
        case 3:
            if (static_cast<unsigned int>(id - 0x66) > 2) {
                return;
            }
            partSet = 0x66;
            break;
        default:
            return;
        }
    }
    mob->StartForm(partSet, 0, -1, 1, 0, 0, 0.0f);
}

// 0x1400d9390: slows the fighter down and pushes it away as another one starts a clash with it.
void Mob::Func0D9390(Mob* mob, int arg) {
    if ((m_flags54 & 0x100) != 0 && m_rateFrames2728 > 0) {
        return;
    }
    if (mob == nullptr) {
        return;
    }
    Eva::EmVector way = mob->m_pos1a70 - m_pos1a70;
    float distance = way.y * way.y + way.x * way.x + way.z * way.z;
    float rate = 0.25f;
    int action = m_sub11d0.m_bacId0b8;
    if (static_cast<unsigned int>(action - 300) <= 109 && static_cast<unsigned int>(action - 360) <= 2) {
        rate = 1.0f;
    }
    m_rateAfter272c = m_rateFrames2728 > 0 ? m_rateAfter272c : m_sub11d0.m_rate0f8;
    m_sub11d0.m_rate0f8 = rate;
    m_rateFrames2728 = static_cast<int>(30.0f * 65536.0f);
    if (distance <= 9.0f) {
        Eva::EmVector push = m_pos1a70 - mob->m_pos1a70;
        float length = std::sqrt(push.y * push.y + push.x * push.x + push.z * push.z);
        if (length != 0.0f) {
            push = push * (1.0f / length);
        }
        push = push * 0.5f;
        ResetPitchTarget();
        m_flags54 |= 0x4000;
        m_push1ec0 = push;
        m_velocity1a90 = push;
        m_pushDecay1ed0 = 0.6f;
    }
    if (arg == 0 && m_mode40 != 2) {
        vf79(100.0f, mob, -1, -1, -1);
        if (vf32(-1) != 0 && !HasBreak()) {
            ChangeState(0x16);
        }
    }
    m_flags54 |= 0x100;
}

// 0x1400e4b20: takes over the state of the fighter that another machine sent.
int Mob::Func0E4B20(NetPacketBase* packet) {
    const MobNetHit* state = static_cast<const MobNetHit*>(MobGetPacketData(packet));
    switch (GetControlKind()) {
    case 1:
    case 3:
        if (state->m_slot3a != m_slot27cc) {
            return 0;
        }
        break;
    }
    Func0DF3A0(state, 0);
    m_value2838 = 0;
    m_flags70 &= 0xedffffff;
    m_sub_a10.Func10D7A0();
    if (IgnoresHit(static_cast<const MobHitSource*>(MobGetPacketData(packet))) != 0) {
        MobNetHit& held = reinterpret_cast<MobNetHit&>(m_pad2740[0]);
        if (MobFunc120BD0(this) != 0 && IsInvincible() && (m_flags70 & 0x40000) != 0) {
            if ((state->m_value34 & 8) == 0) {
                m_flags70 |= 0x2000000;
            }
            if ((held.m_value34 & 8) != 0 && (m_flags70 & 0x8000000) != 0 && (held.m_value34 & 0x40000000) == 0) {
                m_flags70 |= 0x10000000;
            }
        }
        if (MobFunc120BD0(this) != 0) {
            Eva::EmVector pos = Eva::EmMathConst::vW;
            HalfToVector(&pos, reinterpret_cast<const unsigned short*>(&state->m_value08));
            m_sub_a10.Func10DAD0(&pos);
        }
        const MobNetHit* sent = static_cast<const MobNetHit*>(MobGetPacketData(packet));
        if (sent != nullptr) {
            unsigned char kind = sent->m_kind19;
            if (kind == 0x33) {
                m_value2838 = 1;
            } else if (kind == 0x34) {
                m_value2838 = 2;
            } else if (kind >= 0x48 && kind <= 0x4d) {
                m_value2838 = 3;
            }
        }
        m_value273c = 0;
        m_value2834 = 0;
        m_flags70 &= 0xff557ffa;
        m_flags54 &= 0xfffffffb;
        return 0;
    }
    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
        return 0;
    }
    const MobNetHit* sent = static_cast<const MobNetHit*>(MobGetPacketData(packet));
    if (g_mob_battle_sys->Func156120(nullptr) != 0) {
        return 0;
    }
    if (m_value2734 == 1) {
        m_value2734 = 0;
    } else if (m_unk2730 == static_cast<unsigned short>(sent->m_value1a) && sent->m_kind19 != m_sub11d0.m_state3f0) {
        return 0;
    }
    MobNetHit& last = reinterpret_cast<MobNetHit&>(m_pad2740[0]);
    reinterpret_cast<MobNetHit&>(m_pad2760[0x1c]) = last;
    last = *state;
    m_value273c = 1;
    SetSequence34(static_cast<const MobNetHead*>(packet->m_data08)->m_sequence04);
    m_flags70 |= 0x100002;
    reinterpret_cast<MobStateList&>(m_list2840).push_back(std::unique_ptr<MobNetHit>(new (nullptr, -1, nullptr) MobNetHit(last)));
    return 1;
}

// 0x1400e4f10: the same for a state sent as the difference to an earlier one.
int Mob::Func0E4F10(NetPacketBase* packet) {
    if (g_mob_battle_sys->Func156210(g_mob_network->GetSession(), m_index44) == 0) {
        return 0;
    }
    MobStateList& states = reinterpret_cast<MobStateList&>(m_list2840);
    states.erase(std::remove_if(states.begin(), states.end(), [this](const std::unique_ptr<MobNetHit>& state) {
        return state->m_slot3a != m_slot27cc;
    }), states.end());
    MobNetStateDelta delta;
    std::memcpy(&delta, packet->GetData(), static_cast<unsigned int>(packet->GetSize()));
    MobNetHit state;
    int& missed = reinterpret_cast<int&>(m_pad2868[0]);
    const MobNetHit* base;
    if (m_list2840.m_size != 0) {
        MobStateList::iterator it = std::find_if(states.begin(), states.end(), [&delta](const std::unique_ptr<MobNetHit>& state) {
            return state->m_head.m_sequence04 == delta.m_base08;
        });
        if (it == states.end()) {
            if (reinterpret_cast<const MobNetHit&>(m_pad2740[0]).m_slot3a != m_slot27cc) {
                m_flags70 |= 0x4100000;
            }
            ++missed;
            if (missed >= 60) {
                m_flags70 |= 0x4100000;
            }
            return 0;
        }
        if (static_cast<unsigned int>(states.back()->m_head.m_sequence04) > static_cast<unsigned int>(delta.m_head.m_sequence04)) {
            return 0;
        }
        base = it->get();
    } else {
        int own = m_slot27cc;
        int slot = reinterpret_cast<const MobNetHit&>(m_pad2740[0]).m_slot3a;
        if (reinterpret_cast<const MobNetHit&>(m_pad2740[0]).m_head.m_sequence04 != delta.m_base08 || slot != own) {
            m_flags70 |= 0x100000;
            if (slot != own) {
                m_flags70 |= 0x4000000;
            }
            return 0;
        }
        base = &reinterpret_cast<const MobNetHit&>(m_pad2740[0]);
    }
    state.Apply(base, &delta);
    missed = 0;
    CPacketMobState full(&state);
    int taken = Func0E4B20(&full);
    if (taken != 0) {
        states.erase(std::remove_if(states.begin(), states.end(), [&delta](const std::unique_ptr<MobNetHit>& state) {
            return static_cast<unsigned int>(state->m_head.m_sequence04) < static_cast<unsigned int>(delta.m_base08);
        }), states.end());
    }
    return taken;
}

// 0x1400e5f30: ends the effects of the revive gauge, and empties it unless `arg` is set.
void Mob::Func0E5F30(int arg) {
    if (m_sub1fd0.m_value348 > 0) {
        MobVfxSystem* vfx = g_mob_vfx_system;
        MobVfxParam param;
        param.m_owner08 = &m_vfx9e0;
        param.m_effectId00 = 0x19;
        vfx->Play(&param, 0, 0, 1, -1, -1);
        param.m_effectId00 = 0x1a;
        vfx->Play(&param, 0, 0, 1, -1, -1);
    }
    m_sub1fd0.m_value348 = 0;
    m_sub1fd0.m_value34c = 0;
    if (arg == 0) {
        m_sub1fd0.m_stamina338 = 0.0f;
        m_sub1fd0.m_stamina33c = 0.0f;
        m_sub1fd0.m_value340 = 0;
        m_sub1fd0.m_value344 = 0;
    }
}

// 0x1400e60f0: tells the other machines the damage done to each opponent.
void Mob::SendDamageStats(int value) {
    if (IsRemoteKind()) {
        return;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys->Func155F70() == 0) {
        return;
    }
    ++m_value66a8;
    unsigned int& wait = m_sendWait27c4;
    unsigned int& last = m_lastStats27c8;
    if (wait > 0) {
        unsigned int now = timeGetTime();
        if (now - last < wait) {
            return;
        }
        last = now;
    }
    if (g_mob_network == nullptr) {
        return;
    }
    unsigned int own = g_mob_network->m_session50;
    MobNetwork::Func1FD890();
    MobStateDamageStatsData data;
    std::memset(&data, 0, sizeof(data));
    data.m_type00 = 0x22;
    data.m_subType01 = 0x2e;
    data.m_value04 = value;
    data.m_index02 = static_cast<signed char>(GetIndex());
    int count = 0;
    for (int i = 0; i < 6; ++i) {
        if (sys->Func156480(m_index44, i) == 0) {
            data.m_mask08 |= 1 << i;
            data.m_damage0c[count++] = m_stats0b0.m_values314[i];
            if (count >= 3) {
                break;
            }
        }
    }
    data.m_mask08 |= 0x40;
    data.m_total18 = reinterpret_cast<const float&>(m_stats0b0.m_values314[6]);
    for (unsigned int session = 0; session < 6; ++session) {
        if (session != own && MobNetwork::Func1FDA90(session) != 0 && sys->Func156210(own, session) != 0) {
            CPacketMobStateDamageStats packet(&data);
            g_mob_network->SendTo(&packet, session, 0);
        }
    }
}

// 0x1400e62b0: tells the other machines who defeated the fighter.
void Mob::SendFinish(int value) {
    if (IsRemoteKind() || vf62() == 0) {
        return;
    }
    MobStateFinishData data;
    data.m_value04 = value;
    data.m_index02 = static_cast<signed char>(GetIndex());
    data.m_by08 = -1;
    data.m_cast0a = static_cast<short>(GetQuestCastValue());
    data.m_event0c = static_cast<short>(m_sub1fd0.GetEventId());
    if (m_sub_a10.m_mob10 != nullptr) {
        data.m_by08 = static_cast<short>(m_sub_a10.m_mob10->GetIndex());
    } else if (m_sub_b10.Func107520() != nullptr) {
        data.m_by08 = static_cast<short>(m_sub_b10.Func107520()->m_index44);
    } else if (m_link1e20[0] != nullptr) {
        data.m_by08 = static_cast<short>(m_link1e20[0]->m_index44);
    }
    if (data.m_by08 < 0) {
        return;
    }
    CPacketMobStateFinish packet(&data);
    g_mob_network->Send(&packet, 3, 1);
    Mob* winner = MobOfSlot(data.m_by08);
    if (winner != nullptr) {
        winner->RecordKnockOut(this);
        m_knockedOutBy1fc8 = winner->m_index44;
    }
    int side = 0;
    switch (g_mob_battle_sys->GetPlayerSigned(m_index44)->m_side0f8) {
    case 0:
    case 1:
        side = 0;
        break;
    case 2:
        side = -1;
        break;
    }
    g_mob_battle_sys->GetKoCounter()->Func17AA60(side + 1);
}

// 0x1400d26b0: notes the use of a skill in the battle statistics, once per action.
void MobNoteSkillUse(Mob* mob, int mobIdx, int statC, int statB, int slot) {
    const MobStatsB0::Skill* skills = mob->m_stats0b0.GetSkills();
    if (slot != -1) {
        int id = static_cast<short>(skills[slot].m_data00->m_id0a);
        if (mob->m_value668c == id) {
            return;
        }
        mob->m_value668c = id;
        const std::vector<MobHitObject*>& objects = reinterpret_cast<const std::vector<MobHitObject*>&>(mob->m_vec18a0[slot]);
        if (objects.size() > 0) {
            int used = objects[0]->vf31();
            if (static_cast<short>(skills[slot].m_data00->m_id0a) == used) {
                return;
            }
        }
    }
    if (mob->m_value2888 == 0 && g_mob_battle_stats->Func1799D0(mobIdx, statB, slot) != 0 && slot != -1) {
        const MobStatsB0::SkillData* skill = skills[slot].m_data00;
        if (skill != nullptr) {
            int id = static_cast<short>(skill->m_id0a);
            g_mob_battle_stats->Func177CB0(mobIdx, static_cast<unsigned int>(slot) <= 8 ? s_skill_types[slot] : -1, id);
            g_mob_battle_stats->Func177D90(mobIdx, slot);
            g_mob_battle_stats->Func177B00(mobIdx, statC);
            mob->m_value2888 = 1;
        }
    }
    if (slot == 8 && g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(mob->m_index44) &&
        (mob->GetControlKind() & ~2) == 0 && (mob->m_stats0b0.m_flags00 & 0x10) == 0) {
        const char* code = static_cast<const char*>(reinterpret_cast<const MobAction&>(mob->m_sub11d0).GetActiveSkillData());
        if (code != nullptr && std::strncmp(code, "SGS", 3) == 0) {
            System::UserLog::Send(12, 35, 0, 1);
            System::UserLog::Send(13, 23, 0, 0);
        }
    }
}

// Length 1, or the vector itself when it has none.
__forceinline Eva::EmVector MobUnit(const Eva::EmVector& v) {
    float length = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
    if (length != 0.0f) {
        return v * (1.0f / length);
    }
    return v;
}
__forceinline Eva::EmVector MobCross(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector r;
    r.v = _mm_setr_ps(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
    return r;
}
__forceinline float MobDot(const Eva::EmVector& a, const Eva::EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }

// 0x1400d9620: view matrix from `eye` towards `at`.
extern "C" void MobMatrixLookAt(Eva::EmMatrix* out, const Eva::EmVector* eye, const Eva::EmVector* at, const Eva::EmVector* up) {
    Eva::EmVector front = MobUnit(*at - *eye);
    Eva::EmVector side = MobUnit(MobCross(*up, front));
    Eva::EmVector top = MobCross(front, side);
    out->r[0] = _mm_setr_ps(side.x, top.x, front.x, 0.0f);
    out->r[1] = _mm_setr_ps(side.y, top.y, front.y, 0.0f);
    out->r[2] = _mm_setr_ps(side.z, top.z, front.z, 0.0f);
    out->r[3] = _mm_setr_ps(-MobDot(*eye, side), -MobDot(*eye, top), -MobDot(*eye, front), 1.0f);
}

// 0x1400dff20: point on the curve from a to c that b pulls, t from 0 to 1.
void MobBezier(Eva::EmVector* out, const Eva::EmVector* a, const Eva::EmVector* b, const Eva::EmVector* c, float t) {
    float s = t < 0.0f ? 0.0f : MobMin(t, 1.0f);
    float rest = 1.0f - s;
    float mid = (rest + rest) * s;
    float first = rest * rest;
    float last = s * s;
    out->x = b->x * mid + a->x * first + c->x * last;
    out->y = b->y * mid + a->y * first + c->y * last;
    out->z = b->z * mid + a->z * first + c->z * last;
    out->w = 1.0f;
}

// 0x1400c11c0: gives the body the motions that receive the two ultimate skills of fighter `index`.
void Mob::SetUltMotions(const MobPlayerSetup* setup, MobCharacterFiles* files, int index, const MobPlayerSetup* owner, MobCharacterFiles* otherFiles) {
    struct Entry {
        int m_slot00;     // skill slot
        int m_motion04;   // the fighter's own motion for it
        int m_id08;       // what the body knows the motion by
        int m_common0c;   // motion of the other file when it has no special one
        int m_special10;  // first of the special ones
    };
    const Entry entries[2] = {{4, 16, index + 0x42, 0x2c, 0x2f}, {5, 17, index + 0x50, 0x37, 0x3a}};
    if (files == nullptr || otherFiles == nullptr) {
        return;
    }
    MobBcsFile* own = files->m_bcs00;
    MobBcsFile* other = otherFiles->m_bcs00;
    if (own == nullptr || other == nullptr || static_cast<unsigned int>(index) > 13) {
        return;
    }
    int self = m_index44;
    void* table = const_cast<Eva::EAN_HEADER*>(g_mob_files->Func113D60(2));
    MobBattleSys* sys = g_mob_battle_sys;
    for (int i = 0; i < 2; ++i) {
        const Entry& entry = entries[i];
        sys->Func158040(self, i, index, 0);
        const short* skills = owner->m_skills34;
        Mob* mob = static_cast<unsigned int>(index) < 14 ? sys->m_mobs3a58[index] : nullptr;
        if (mob != nullptr && mob->m_stats0b0.HasPartner() != 0) {
            Mob* partner = mob->m_stats0b0.GetPartner();
            if (partner != nullptr) {
                skills = sys->GetSetupOf(partner->m_index44)->m_skills34;
            }
        }
        const short* id = &skills[entry.m_slot00];
        if (*id == -1) {
            continue;
        }
        const MobStatsB0::SkillData* skill = MobFindSkillData(entry.m_slot00, *id);
        if (skill == nullptr) {
            continue;
        }
        const MobUltMotions* motions = MobFindUltMotions(table, skill);
        if (motions == nullptr) {
            continue;
        }
        if (MobIsAvatar(setup->m_chara00) != 0) {
            const MobBcsHeader* header = own->m_header08;
            if (header == nullptr) {
                continue;
            }
            int common = entry.m_common0c;
            void* motion = other->GetMotion(common);
            if (header->m_value2d == 1) {
                void* own1 = other->GetMotion(common + 1);
                if (own1 != nullptr) {
                    motion = own1;
                }
            } else if (header->m_value2c == 4) {
                void* own2 = other->GetMotion(common + 2);
                if (own2 != nullptr) {
                    motion = own2;
                }
            }
            if (motion != nullptr) {
                m_body4d8->vf24(static_cast<short>(entry.m_id08), motion);
            }
        } else {
            int kind = 0;
            void* motion = nullptr;
            for (int j = 0; j < 2; ++j) {
                int slot = entries[j].m_slot00;
                if (MobSameSkill(*id, setup->m_skills34[slot]) != 0) {
                    void* found = own->GetMotion(entries[j].m_motion04);
                    if (found != nullptr) {
                        kind = setup->m_values58[slot];
                        motion = found;
                    }
                }
            }
            if (motion == nullptr) {
                int special = 0;
                for (int k = 0; k < 8; ++k) {
                    int model = motions->m_modelsa0[k];
                    if (model >= 0 && model == m_stats0b0.m_model0c) {
                        motion = other->GetMotion(entry.m_special10 + special);
                        if (motion != nullptr) {
                            kind = 1;
                            goto found;
                        }
                    }
                    ++special;
                }
                kind = 0;
                motion = other->GetMotion(entry.m_common0c);
            }
        found:
            m_body4d8->vf24(static_cast<short>(entry.m_id08), motion);
            sys->Func158040(self, i, index, kind);
        }
    }
}

// 0x1400c7ac0: lets go of everything the fighter owns.
void Mob::vf15() {
    if ((m_stats0b0.m_flags00 & 0x11) == 0x11 && m_body4d8 != nullptr) {
        m_body4d8->vf27(m_stats0b0.m_partSet08, 2, 1);
    }
    MobDestroy(m_bad_status.m_obj1f8);
    m_files4d0 = nullptr;
    m_vfx9e0.Func121360();
    m_list6678.ClearNodes();
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && sys->GetGoal() != nullptr) {
        if (m_body4d8 != nullptr) {
            PhysWorldEntry* world = static_cast<int>(g_phys_worlds.size()) > 0 ? g_phys_worlds[0] : nullptr;
            m_body4d8->vf35(world != nullptr ? world->m_world70 : nullptr);
        }
    } else {
        PhysWorldEntry* world = static_cast<int>(g_phys_worlds.size()) > 0 ? g_phys_worlds[0] : nullptr;
        if (world != nullptr) {
            if (m_body4d8 != nullptr) {
                m_body4d8->vf35(world->m_world70);
            }
        } else if (m_body4d8 != nullptr) {
            m_body4d8->vf34(nullptr);
        }
    }
    if (m_body4d8 != nullptr) {
        m_body4d8->vf174(1);
        m_body4d8 = nullptr;
    }
    vf35();
    m_state4e8 = nullptr;
    m_files4f0[0] = nullptr;
    m_files4f0[1] = nullptr;
    for (int i = 0; i < 9; ++i) {
        m_skillFiles500[i] = nullptr;
    }
    MobRelease(m_sequencer548);
    for (int i = 0; i < 9; ++i) {
        MobRelease(m_skillSequencers550[i]);
    }
    for (int i = 0; i < 14; ++i) {
        for (int j = 0; j < 9; ++j) {
            MobRelease(m_borrowedSequencers5b0[i][j]);
        }
    }
    MobRelease(m_sequencer598);
    MobRelease(m_sequencer5a0);
    MobRelease(m_sequencer5a8);
    Common::PortraitManager* portraits = Common::PortraitManager::GetInstancePtr();
    if (portraits != nullptr) {
        for (int i = 0; i < 4; ++i) {
            portraits->ReleasePortraitUnit(m_portrait9a4[i]);
            m_portrait9a4[i] = 0xffffffff;
            portraits->ReleasePortraitUnit(m_portrait9b4[i]);
            m_portrait9b4[i] = 0xffffffff;
            portraits->ReleasePortraitUnit(m_portrait9c4[i]);
            m_portrait9c4[i] = 0xffffffff;
        }
    }
    MobDestroy(m_bad_status.m_obj210);
    MobDestroy(m_obj9d8);
    MobRelease(m_vfx9e0.m_obj18);
    MobRelease(m_vfx9e0.m_obj10);
    MobDestroy(m_vfx9e0.m_obj20);
    MobRelease(m_bad_status.m_relation1e8);
    MobRelease(m_bad_status.m_hook1f0);
    MobDestroy(m_bad_status.m_obj208);
    MobRelease(m_bad_status.m_obj200);
    for (int i = 0; i < 0x56; ++i) {
        MobRelease(m_sub11d0.m_states3f8[i]);
    }
}

// 0x1400ce4c0: the fighter was hit: its state, hit stop and the shaking that follow.
void Mob::vf76(const MobHitReaction* hit) {
    int state = hit->m_state00;
    if ((hit->m_flags04 & 0x80) != 0) {
        m_flags54 |= 0x40000;
    }
    if (hit->m_stop08 > 0.0f && (hit->m_flags04 & 0x2000) == 0) {
        MobRaise(m_value1ea8, hit->m_stop08);
        m_flags54 |= 0x8000;
    }
    unsigned int hitFlags = m_hitFlags1df8;
    if ((hitFlags & 0x4000) != 0 && hit->m_record18 != nullptr) {
        m_hitTarget1dd0[0] = hit->m_record18->GetTarget()[0];
        m_hitTarget1dd0[1] = hit->m_record18->GetTarget()[1];
        m_hitTarget1dd0[2] = hit->m_record18->GetTarget()[2];
    }
    if ((hitFlags & 0x40000) != 0) {
        m_sub1fd0.m_target_mode164 = -1;
        m_sub1fd0.m_target050 = nullptr;
        m_sub1fd0.m_value058 = 0;
        m_sub1fd0.Func10F940();
    }
    m_flags5c &= ~0x8000u;
    if ((hit->m_flags04 & 2) != 0 && (hit->m_state00 == 0x15 || hit->m_state00 == 0x16)) {
        int broken = 0;
        if ((hit->m_flags04 & 0x200) != 0) {
            m_flags5c |= 0x8000;
            broken = 1;
        }
        if (g_mob_network->Func1FDA40() != 0) {
            if ((m_flags54 & 0x40000) != 0) {
                m_sendFlags2724 |= 1;
            }
            if ((m_flags5c & 0x8000) != 0) {
                m_sendFlags2724 |= 2;
            }
            if ((hit->m_flags04 & 0x1000) != 0) {
                m_sendFlags2724 |= 4;
            }
            m_flags70 |= 0x20;
        }
        unsigned int last = hit->m_flags04 & 0x1000;
        Mob* link = m_link1e20[0];
        if (link != nullptr) {
            Func0E7460(link, 0, broken, last != 0);
        } else if (last != 0) {
            m_flags60 |= 0x40000;
        }
    } else if (state != 0) {
        m_value6690 = -1;
        if (state == 0x2c) {
            MobHitRecord* record = hit->m_record18;
            int kind = vf74(record->m_pos10, 0, record->m_table70->GetFlag(), 0);
            const MobHitEntry* entry = &hit->m_record18->m_table70->m_entries[kind];
            if (entry != nullptr && entry->m_code00 == 0x1f) {
                m_value6690 = hit->m_record18->m_other48->m_index44;
            }
        }
        int current = m_sub11d0.m_state3f0;
        if ((current >= 0x28 && current <= 0x2d) || current == 0x18) {
            if (current != state) {
                ChangeState(state);
            } else if (current == 0x2a) {
                MobHitRecord* record = hit->m_record18;
                int kind = vf74(record->m_pos10, 0, record->m_table70->GetFlag(), 0);
                const MobHitEntry* entry = &hit->m_record18->m_table70->m_entries[kind];
                if (entry != nullptr && entry->m_code00 == 0x10 && entry->GetValue60() > 0.0f && m_sub11d0.m_states3f8[0x2a] != nullptr) {
                    reinterpret_cast<MobState4E8*>(m_sub11d0.m_states3f8[0x2a])->vf01();
                }
            }
        } else if (current == 0x30) {
            ChangeState(0x32);
        } else if ((hit->m_flags04 & 0x400) == 0) {
            ChangeState(state);
        } else {
            MobBattleSys* sys = g_mob_battle_sys;
            if (sys != nullptr && hit->m_record18->m_mob40 != nullptr && hit->m_record18->m_other48 != nullptr) {
                if (sys->Func156480(hit->m_record18->m_other48->m_index44, hit->m_record18->m_mob40->m_index44) != 0) {
                    reinterpret_cast<int&>(m_sub6430.m_pad160[0]) = 0;
                    ChangeState(0x52);
                } else {
                    if (static_cast<unsigned int>(GetControlKind()) <= 1) {
                        PlayEntranceEffects();
                        if (g_mob_network->Func1FDA40() != 0) {
                            m_flags70 |= 0x400000;
                        }
                    }
                    ChangeState(state);
                }
            }
        }
    }
    float stop = hit->m_stop0c;
    float slow = hit->m_stop10;
    if (stop < 0.0f) {
        m_value1eac = -1.0f;
        m_value1eb0 = -1.0f;
    } else {
        if (stop > m_value1eac) {
            m_value1eac = stop;
        }
        if (slow > m_value1eb0) {
            m_value1eb0 = slow;
        }
    }
    if ((hit->m_flags04 & 4) != 0) {
        m_flags54 |= 0x400;
    }
    if ((hit->m_flags04 & 8) != 0) {
        m_flags54 |= 0x800;
    }
    if ((hit->m_flags04 & 0x10) != 0) {
        m_flags54 |= 0x80000;
    }
    if ((hit->m_flags04 & 0x20) != 0) {
        m_flags54 |= 0x20000000;
    }
    if ((hit->m_flags04 & 0x40) != 0) {
        m_flags54 |= 0x40000000;
    }
    m_value1f30 = 1;
    MobBattleSys* sys = g_mob_battle_sys;
    if (static_cast<unsigned short>(hit->m_shake14 - 14) <= 1 || static_cast<unsigned short>(hit->m_shake14) <= 2) {
        MobModeGate* gate = g_mob_mode_gate;
        if (gate != nullptr && ((sys != nullptr && sys->IsLocalPlayer(m_index44)) || gate->IsWatching(this) != 0 || sys->Func155F80() != 0)) {
            gate->Shake(hit->m_shake14, hit->GetShakeTime(), this);
        }
        if (m_bad_status.m_obj200 != nullptr) {
            reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, hit->m_shake14);
        }
    }
    if (hit->m_shake14 == 6 && m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, 6);
    }
    if (hit->m_shake14 == 10 && m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, 10);
    }
    if (hit->m_shake14 == 7 && m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, 7);
    }
    if (hit->m_shake14 == 8 && m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, 8);
    }
    m_obj9d8->Func17540();
    if (static_cast<unsigned int>(GetControlKind()) <= 1 && (hit->m_flags04 & 0x400) == 0) {
        ApplyHitStatus();
    }
    MobRelation* relation = m_bad_status.m_relation1e8 != nullptr ? m_bad_status.m_relation1e8 : &g_mob_default_relation;
    relation->OnHit(this, hit);
}

// 0x1400d0a10: puts `mob` into step `index` of the transformation in a skill slot; some skills only answer with a number of their own.
int Mob::Func0D0A10(Mob* mob, int kind, int index, int arg4) {
    if (kind == 8) {
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[8].m_data00;
        if (skill == nullptr) {
            return 0;
        }
        if (std::strcmp(skill->m_code00, "GS1") == 0) {
            return 100;
        }
        if (std::strcmp(skill->m_code00, "GS2") == 0) {
            return 101;
        }
        if (std::strcmp(skill->m_code00, "GS3") == 0) {
            return 102;
        }
        if (std::strcmp(skill->m_code00, "GS4") == 0) {
            return 103;
        }
        if (std::strcmp(skill->m_code00, "ULT") == 0) {
            return 104;
        }
        if (std::strcmp(skill->m_code00, "SSF") == 0) {
            return 105;
        }
        if ((skill->m_flags58 & 4) != 0) {
            if (skill->m_count3c >= index + 1) {
                return 1;
            }
        } else {
            short base = skill->m_partSet40;
            int partSet = base;
            if (skill->m_count3c >= index + 1) {
                int form = skill->m_firstKind3a + index;
                if (base > -1) {
                    partSet = base + index;
                }
                mob->StartForm(partSet, 1, form, arg4, 0, 0, 0.0f);
                return 1;
            }
        }
    } else if (kind == 4 || kind == 5) {
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[kind].m_data00;
        if (skill == nullptr) {
            return 0;
        }
        if (std::strcmp(skill->m_code00, "SS1") == 0) {
            return 100;
        }
        if (std::strcmp(skill->m_code00, "SS2") == 0) {
            return 101;
        }
        if (std::strcmp(skill->m_code00, "SS3") == 0) {
            return 102;
        }
        if (std::strcmp(skill->m_code00, "ULT") == 0) {
            return 104;
        }
        if (std::strcmp(skill->m_code00, "SSF") == 0) {
            return 105;
        }
        if (std::strcmp(skill->m_code00, "VS1") == 0) {
            return 100;
        }
        if (std::strcmp(skill->m_code00, "VS2") == 0) {
            return 101;
        }
        short base = skill->m_partSet40;
        int form = base;
        if (skill->m_count3c >= index + 1) {
            int partSet = form;
            if (base > -1) {
                partSet = form + index;
            }
            if (std::strcmp(skill->m_code00, "EVL") == 0) {
                form = 7;
            } else if (std::strcmp(skill->m_code00, "EVS1") == 0) {
                form = 8;
            } else if (std::strcmp(skill->m_code00, "EVS2") == 0) {
                form = 9;
            } else {
                return 0;
            }
            mob->StartForm(partSet, 1, form, arg4, 0, 0, 0.0f);
            return 1;
        }
    }
    return 0;
}

// 0x1400d12d0: looks for a hit of the frame that grabs the fighter back.
void Mob::vf71(MobHitList* list, MobGrabResult* result) {
    if (IsInvincible()) {
        return;
    }
    if (MobStateFunc120650(m_sub11d0.m_state3f0) == 0 && (m_flags58 & 0x2000000) != 0 && MobStateFunc120650(m_sub11d0.m_state3f0) == 0) {
        return;
    }
    if ((m_flags5c & 0x1000) != 0 || MobFunc120520(this) != 0) {
        return;
    }
    int count = list->m_count18068;
    if (count <= 0) {
        return;
    }
    int layer = Hit::GetShotAttackLayer(this);
    __int64 guard = Func11F880(0);
    for (__int64 i = 0; i < count; ++i) {
        MobHitRecord* record = &list->m_records[i];
        if (record->m_mob40 != this || record->m_id34 != layer || record->m_table70 == nullptr) {
            continue;
        }
        if (MobFunc10BB20(this, record) != 0) {
            continue;
        }
        if (record->m_mob40 != nullptr && MobFunc120BD0(record->m_mob40) != 0) {
            continue;
        }
        if (record->m_other48 != nullptr && MobFunc120BD0(record->m_other48) != 0) {
            continue;
        }
        if (record->m_other48 != nullptr && (record->m_other48->m_sub11d0.m_state3f0 == 0x41 || MobFunc120520(record->m_other48) != 0)) {
            continue;
        }
        if (record->m_other48 != nullptr && Func0C3AE0() != 0 &&
            ((m_flags5c & 0x100) != 0 || IsLowHealthFlag10() || IsLowHealthFlag200())) {
            int slot = record->m_skillSlot80;
            int passes = 0;
            if (slot == -1) {
                break;
            }
            const char* code = record->m_other48->m_stats0b0.GetSkills()[slot].m_data00->m_code00;
            if (std::strcmp(code, "BUL2") == 0 || std::strcmp(code, "PSS") == 0 || std::strcmp(code, "PSA") == 0 ||
                std::strcmp(code, "PSM") == 0 || std::strcmp(code, "GGG") == 0 || std::strcmp(code, "BCG") == 0 ||
                std::strcmp(code, "HAI") == 0 || std::strcmp(code, "ESP") == 0) {
                passes = 1;
            }
            if (static_cast<unsigned int>(slot) > 6 && slot != 8 && passes == 0) {
                break;
            }
        }
        int flag = record->m_table70->GetFlag();
        int isKind1 = MobIsKind1(record->m_kindd8);
        int kind = vf74(record->m_pos10, 0, flag, isKind1);
        if (guard != 0 && (kind != 3 || isKind1 != 0)) {
            kind = 5;
        }
        MobHitEntry* entry = &record->m_table70->m_entries[kind];
        int code = entry->m_code00;
        if ((m_flags54 & 0x30) == 0 && vf62() != 0 && code <= 3) {
            continue;
        }
        if (vf62() != 0) {
            continue;
        }
        if ((record->m_flags90 & 0x10000) == 0 && m_time1ea0 > 0.0f) {
            if (m_code1e9c == code) {
                continue;
            }
            m_code1e9c = -1;
            m_time1ea0 = 0.0f;
        }
        int out1;
        float out2;
        int out4;
        int out5;
        Func0DF7B0(entry, list, record, kind, &out1, &out2, &code, &out4, &out5);
        if (m_mode40 == 1) {
            if (record->m_other48 != nullptr && record->m_other48->m_sub1fd0.m_kind31c == 0xc) {
                continue;
            }
            if (MobFunc13ABD0(this, record, result) == 0) {
                continue;
            }
            code = entry->m_code00;
        }
        if (code != 10) {
            continue;
        }
        if ((vf77(-1) == 0xe || vf77(-1) == 0x19) && (record->m_attackerLayer38 == 0x26 || record->m_attackerLayer38 == 0x28)) {
            continue;
        }
        if (record->m_other48 == nullptr || record->m_other48->m_sub1fd0.GetTarget() != this) {
            continue;
        }
        MobBattleObj4AB8* obj = MobGetBattleObj4AB8();
        if (obj != nullptr) {
            obj->Func65C70(this, record, kind, 1, 0);
        }
        __int64 other = record->m_other48->m_index44;
        result->m_mob00 = this;
        result->m_others08[other] = record->m_other48;
        result->m_hits80[other].m_record08 = record;
        result->m_hits80[other].m_entry10 = entry;
        result->m_hits80[other].m_data00 = record->m_data78;
        result->m_category248 = Hit::GetHitLayerCategory(record->m_attackerLayer38);
        Func0E6AA0(entry, record->m_data78);
    }
}

// 0x1400df3a0: health, ki and stamina that another machine sent; `arg2` 1 takes only the health.
void Mob::Func0DF3A0(const void* hit, int arg2) {
    const MobNetState* state = static_cast<const MobNetState*>(hit);
    float health = state->m_health24;
    int alive = 1;
    if (xv2p_ProtectIsGbbMode() != 0) {
        if (state->m_team31 != m_sub1fd0.m_event_id330) {
            return;
        }
        MobQuestSys* quest = g_mob_quest_sys;
        if (quest != nullptr) {
            if (quest->Func80F3C0(state->m_slot3a, this, 2) == 0) {
                return;
            }
            if (HalfToFloat(state->m_stamina2e) < m_stats0b0.m_factor16c) {
                MobQuestChara* chara = quest->FindChara(state->m_team31);
                if (chara != nullptr && (chara->m_flags304 & 4) != 0) {
                    alive = 0;
                    health = 0.0f;
                }
            }
        }
    }
    int defeated = vf62();
    m_stats0b0.m_value50 = MobMin(m_stats0b0.m_factor054, health);
    if (m_stats0b0.m_value50 <= 0.0f) {
        if (defeated == 0) {
            vf61();
        }
    } else if (defeated != 0 && alive != 0) {
        vf60();
    }
    if (arg2 != 0) {
        return;
    }
    m_stats0b0.m_ki05c = HalfToFloat(state->m_ki2a);
    if (HalfToFloat(static_cast<unsigned short>(FloatToHalf(m_stats0b0.m_maxKi060))) <= m_stats0b0.m_ki05c) {
        m_stats0b0.m_ki05c = m_stats0b0.m_maxKi060;
    }
    float value = HalfToFloat(state->m_value2c);
    if (m_mode40 == 1) {
        Func0BBCB0(state);
    } else if (m_mode40 == 2) {
        Func0BBCB0Of2(state);
    } else if (m_mode40 == 3) {
        Func0BA960(state);
    } else {
        m_stats0b0.m_hp0bc = value;
        MobHalvesToFloats(&m_stats0b0.m_hp0bc, &state->m_value2c, 1);
        unsigned short most = 0;
        MobFloatsToHalves(&most, &m_stats0b0.m_factor0c0, 1);
        if (HalfToFloat(most) <= m_stats0b0.m_hp0bc) {
            m_stats0b0.m_hp0bc = m_stats0b0.m_factor0c0;
        }
    }
    if (vf62() != 0 && (state->m_flags34 & 0x8000000) != 0) {
        MobHalvesToFloats(&m_sub1fd0.m_stamina338, &state->m_stamina2e, 1);
        m_sub1fd0.m_stamina33c = m_sub1fd0.m_stamina338;
    }
    m_flags5c &= ~0x400000u;
    if ((state->m_flags34 & 0x20000000) != 0) {
        m_flags5c |= 0x400000;
    }
    m_sub6430.m_flag164 = state->m_value29;
}

// 0x1400e7a00: gives the fighter the files of its next transformation: 0 when it starts, 1 when it ends.
int Mob::Func0E7A00(int arg) {
    const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[8].m_data00;
    int changed = 0;
    int self = m_index44;
    if (skill == nullptr) {
        return 0;
    }
    int form = skill->m_firstKind3a;
    __int64 step = m_sub1fd0.m_value320;
    if ((skill->m_flags58 & 4) != 0) {
        form += static_cast<int>(step);
    }
    if (form != m_sub1fd0.m_kind31c) {
        return 0;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return 0;
    }
    MobCharacterFiles* files = sys->GetFormFiles(self, arg);
    if (files == nullptr) {
        return 0;
    }
    int owner = m_stats0b0.m_partner300;
    const MobPlayerSetup* setup = sys->GetSetup(owner < 0 ? self : owner);
    MobBodyPose pose = *reinterpret_cast<const MobBodyPose*>(&m_body4d8->vf104(-1)->m_value28);
    float poseTime = m_body4d8->vf104(-1)->m_value78;
    if (skill->GetFormCharas()[step] > -1 && skill->GetPartSets()[step] > -1) {
        MobModeGate* gate = g_mob_mode_gate;
        MobStatsB0 stats = m_stats0b0;
        unsigned int flags54 = m_flags54;
        unsigned int flags58 = m_flags58;
        unsigned int flags5c = m_flags5c;
        unsigned int flags60 = m_flags60;
        Mob* watched = gate->Func0B9210();
        m_vfx9e0.Func121360();
        MobLayerMotion layers[2];
        for (int i = 0; i < 2; ++i) {
            void* motion = m_body4d8->vf125(i);
            if (motion != nullptr && MobMotionIsOver(motion) != 0) {
                layers[i].m_state04 = *m_body4d8->vf128(i);
                layers[i].m_frame18 = m_body4d8->vf129(i);
                layers[i].m_on00 = 1;
            } else {
                layers[i].m_on00 = 0;
            }
        }
        if (m_bad_status.m_obj1f8 != nullptr) {
            m_bad_status.m_obj1f8->Func11C9E0();
        }
        SetCharacterFiles(files);
        vf16(0, 0);
        PhysVarChar* physics = m_owned4e0;
        if (physics != nullptr && form == 14) {
            if (arg == 0) {
                physics->Func141230(1);
                physics->Func1412C0(0);
            } else if (arg == 1) {
                physics->Func141230(0);
                physics->Func1412C0(1);
            }
        }
        MobShareMotion share = {&sys};
        for (int i = 0; i < 14; ++i) {
            if (self != i) {
                share.Share(self, i);
                share.Share(i, self);
            }
        }
        Func0D9E10();
        m_stats0b0.m_factor054 = stats.m_factor054;
        m_stats0b0.m_value50 = stats.m_value50;
        m_stats0b0.m_maxKi060 = stats.m_maxKi060;
        m_stats0b0.m_ki05c = stats.m_ki05c;
        m_stats0b0.m_factor0c0 = stats.m_factor0c0;
        m_stats0b0.m_hp0bc = stats.m_hp0bc;
        m_stats0b0.m_partnerChara334 = stats.m_partnerChara334;
        m_stats0b0.m_partnerCostume338 = stats.m_partnerCostume338;
        if (xv2p_ProtectIsGbbMode() != 0) {
            MobQuestCastSlots* cast = reinterpret_cast<MobQuestCastSlots*>(MobFindQuestChara(this));
            if (cast != nullptr) {
                cast->vf40(&m_stats0b0, 0, 0, cast->vf85(), 1);
            }
        }
        for (int i = 0; i < 2; ++i) {
            if (layers[i].m_on00 != 0) {
                m_body4d8->vf124(i, layers[i].m_state04.m_motion00, layers[i].m_state04.m_rate04, layers[i].m_state04.m_value08,
                                 layers[i].m_state04.m_blend0c, layers[i].m_state04.m_value10, layers[i].m_frame18);
            }
        }
        MobAction& action = reinterpret_cast<MobAction&>(m_sub11d0);
        const int* entry = MobFindBacEntry(&m_sub11d0, m_sub11d0.m_bacId0b8, m_sub11d0.m_pad0a0 + 0x10, 0, nullptr);
        if (entry != nullptr && entry[1] > 0) {
            int frame = action.GetCurrentLocalAnimFrame();
            PlayAction(m_sub11d0.m_bacId0b8);
            if (m_body4d8 != nullptr) {
                MobBodyAnim* anim = m_body4d8->vf104(-1);
                if (anim != nullptr) {
                    MobBodyAnimSetFrame(anim, static_cast<float>(static_cast<unsigned short>(frame)) * (1.0f / 65536.0f) + static_cast<float>(frame >> 16));
                }
            }
            action.AdvanceFrame(0.0f);
        } else {
            PlayAction(0);
        }
        m_flags54 = flags54;
        m_flags58 = flags58;
        m_flags5c = flags5c;
        m_flags60 = flags60;
        if (watched == nullptr || m_index44 == watched->m_index44) {
            if (gate->Func0B9260(0) == 9) {
                gate->SetTarget(watched);
            } else {
                gate->Func0B95A0();
                gate->SetTarget(watched);
                gate->Func0B9510();
            }
        }
        changed = 1;
    } else {
        int id = static_cast<short>(skill->m_id08);
        unsigned int actionMask = arg != 1 ? 0x1000 : 0x20000000;
        unsigned int commandMask = arg != 1 ? 0x2000 : 0x40000000;
        if (MobSkillHasFile(id, actionMask) != 0) {
            m_sub11d0.m_sets28[4] = files->Func113D40(4);
            changed = 1;
        }
        if (MobSkillHasFile(id, commandMask) != 0) {
            const MobCommandTable* commands = files->Func113D80(0);
            if (commands != nullptr && m_state4e8 != nullptr) {
                reinterpret_cast<Command*>(m_state4e8)->SetBaseBcm(reinterpret_cast<BcmFile*>(const_cast<MobCommandTable*>(commands)));
                changed = 1;
            }
        }
    }
    if (arg == 0 && reinterpret_cast<int&>(m_sub6430.m_pad0dc[0]) == 4) {
        return Func0DA420(4);
    }
    MobBody* body = m_body4d8;
    if (body != nullptr) {
        MobBcsFile* bcs = files->m_bcs00;
        if (bcs != nullptr) {
            const void* table = g_mob_files->Func113D60(1);
            if (table != nullptr) {
                const MobSkillSetRecord* record = nullptr;
                if ((skill->m_flags58 & 4) != 0) {
                    if (skill->GetSkillSets()[step] > -1) {
                        record = MobFindSkillSet(table, skill->GetFormCharas()[step], skill->GetPartSets()[step], skill->GetSkillSets()[step]);
                    }
                } else if (skill->GetSkillSets()[0] > -1) {
                    record = MobFindSkillSet(table, setup->m_chara00, setup->m_costume04, skill->GetSkillSets()[0]);
                }
                if (record != nullptr) {
                    for (int i = 0, part = 12; i < 9; ++i, ++part) {
                        int id = -1;
                        if (arg >= 1) {
                            id = record->m_skills08[i];
                        } else if (arg == 0) {
                            id = setup->m_skills34[i];
                        }
                        int first = static_cast<unsigned int>(i) <= 8 && s_skill_types[i] >= 0 ? MobSkillFunc2C5B70(s_skill_types[i]) : 0;
                        if (id != -1 && id < first - 1) {
                            continue;
                        }
                        if (id < first) {
                            id = -1;
                        }
                        Func0D86E0(files, i, id);
                        void* motion = bcs->GetMotion(part);
                        if (motion != nullptr) {
                            body->vf24(static_cast<short>(part), motion);
                        }
                    }
                    m_obj9d8->Func115D70();
                    changed = 1;
                }
            }
        }
    }
    m_body4d8->vf20(m_body4d8->vf162(), &pose, 0);
    MobBodyAnimSetFrame(m_body4d8->vf104(-1), poseTime);
    return changed;
}

// 0x1400c3410: steps the action and the motion of the body, and works out how far the root moved.
void Mob::vf38(float seconds) {
    MobBody* body = m_body4d8;
    if (body == nullptr) {
        return;
    }
    if (Common::IsRenderRate30() != 0) {
        seconds = m_seconds7c;
    }
    seconds *= m_sub11d0.m_rate0f8;
    if (m_value1eac > 0.0f && m_value1eb0 > 0.0f) {
        seconds *= m_value1eb0;
    }
    if ((m_flags54 & 0x2000) != 0) {
        seconds = 0.0f;
    }
    reinterpret_cast<MobAction&>(m_sub11d0).m_deltaTime3c8 = seconds;
    MobAction* action = reinterpret_cast<MobAction*>(&m_sub11d0);
    m_sub11d0.Invoke(&MobSub11D0::vf09);
    float full = seconds;
    const MobHitSource* sent = reinterpret_cast<const MobHitSource*>(&m_pad2740[0]);
    if (IsRemoteKind() && IgnoresHit(sent) == 0) {
        // The motion waits for the machine that owns the fighter.
        if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 1 && reinterpret_cast<const float&>(m_value2834) <= 0.0f) {
            seconds *= m_value2814;
        } else {
            seconds = 0.0f;
        }
        if (!IsRemoteKind() || m_value273c != 1) {
            MobBodyAnim* anim = body->vf104(-1);
            if (anim != nullptr && action->IsReplayActive() == 0 && MobBodyAnimLoops(anim) == 0) {
                float next = anim->m_value78;
                next += seconds;
                if (next >= anim->m_value30) {
                    seconds = 0.0f;
                }
            }
        }
    }
    int root = body->GetRootNode(0);
    int mode = m_value27b8;
    Eva::EmVector before = body->GetSkeleton()->GetNodeLocalTransform(root).translate;
    Eva::EmMatrix turn;
    SetRotationFromAngles(&turn, 0.0f, m_motion1cb0[0], m_motion1cb0[4]);
    body->vf60(&turn);
    float pitch = m_value1ce4 != 0 && m_value1ce8 == 0 ? 0.0f : m_motion1cb0[2];
    float half = pitch * 0.5f;
    Eva::EmQuat tilt;
    tilt.v = _mm_set_ps(std::cos(half), 0.0f, 0.0f, std::sin(half));
    body->SetRotation(tilt);
    MobBody* placed = m_body4d8;
    {
        Eva::EmVector place = m_pos1a70 - m_bodyOffset1b10;
        placed->vf59(&place);
    }
    float step;
    if (mode == 2) {
        step = 0.0f;
    } else {
        MobBodyAnim* anim = body->vf104(-1);
        if (anim != nullptr) {
            if (IsRemoteKind() && IgnoresHit(sent) == 0 && (m_flags54 & 0x2000) == 0) {
                float end = anim->m_value7c;
                float frames = reinterpret_cast<const float&>(m_value2834) * 60.0f;
                float next = anim->m_value78;
                next += frames;
                MobBodyAnimSetFrame(anim, next);
                anim->m_value7c = frames * anim->m_value44 + end;
            }
            anim->m_value134 = full * anim->m_value84 * 60.0f * anim->m_value3c;
        }
        body->vf02(GetFpfValue() != 0 ? 0.0f : seconds);
        step = seconds + reinterpret_cast<const float&>(m_value2834);
    }
    int changed = action->AdvanceFrame(step);
    if (m_sub11d0.m_value114 != -1 && m_sub11d0.m_state3f0 == 0x12 &&
        (m_state4e8->vf33(m_sub11d0.m_value114, m_sub11d0.m_value118) == 0 || (m_flags70 & 0x8000) != 0)) {
        if (reinterpret_cast<MobAction&>(m_sub11d0).m_unk10c != 0) {
            MobActionFunc0EEEE0(action);
        }
        reinterpret_cast<MobAction&>(m_sub11d0).m_unk10c = 0;
        MobBodyAnim* anim = body->vf104(-1);
        if (anim != nullptr) {
            MobBodyAnimSetLoop(anim, 0, -1.0f, -1.0f);
        }
    }
    if (reinterpret_cast<MobAction&>(m_sub11d0).m_loopStart12c != -1 && m_sub11d0.m_state3f0 == 0x12) {
        if (m_state4e8->vf33(reinterpret_cast<MobAction&>(m_sub11d0).m_loopStart12c, reinterpret_cast<MobAction&>(m_sub11d0).m_loopEnd130) != 0 &&
            (m_flags70 & 0x800000) == 0) {
            MobActionFunc0EF940(action);
        } else {
            MobActionFunc0EEDB0(action);
        }
    }
    MobActionFunc0F41D0(action);
    if (changed == 0) {
        const BacType00Animation* running = reinterpret_cast<MobAction&>(m_sub11d0).m_curAnimD8;
        m_sub11d0.Invoke(&MobSub11D0::vf04);
        if (action->IsOnLastAnim() == 0) {
            unsigned int frame = m_sub11d0.m_value0d0;
            if (frame > static_cast<unsigned int>(reinterpret_cast<MobAction&>(m_sub11d0).m_endFrameF4)) {
                action->vf00();
            }
        }
        if ((reinterpret_cast<MobAction&>(m_sub11d0).m_flags20 & 4) != 0) {
            body->vf02(0.0f);
        }
        if (running != reinterpret_cast<MobAction&>(m_sub11d0).m_curAnimD8) {
            changed = 1;
            action->vf22();
            action->vf25();
            action->vf26();
        }
    }
    if (GetFpfValue() == 0) {
        body->vf03(seconds + reinterpret_cast<const float&>(m_value2834));
    }
    m_vec1ab0 = body->GetSkeleton()->GetNodeLocalTransform(root).translate - before;
    if (changed != 0) {
        if (Common::IsRenderRate60() == 0) {
            if ((m_flags54 & 0x1000) != 0) {
                m_vec1ab0 = Eva::EmMathConst::vZero;
            }
        } else {
            m_vec1ab0 = Eva::EmMathConst::vZero;
        }
    }
    if (m_sub1fd0.m_kind31c == 0xc) {
        Eva::EmVector scale = body->GetSkeleton()->GetNodeLocalTransform(root).scale;
        m_vec1ab0.x *= scale.x;
        m_vec1ab0.y *= scale.y;
        m_vec1ab0.z *= scale.z;
    }
    MobVfx9F0* trail = m_vfx9e0.m_obj10;
    unsigned int ticks = static_cast<unsigned int>(full * 3932160.0f);
    trail->vf01(ticks);
    m_vfx9e0.m_obj18->vf01(ticks);
    if (GetFpfValue() == 1 && m_files4d0 != nullptr) {
        const FpfHeader* fpf = GetLoadedFpf(reinterpret_cast<const BattleCharacterFiles*>(m_files4d0));
        if (fpf != nullptr && m_body4d8 != nullptr &&
            MatchesFpf(fpf, m_stats0b0.m_character04, m_stats0b0.m_partSet08, m_body4d8->GetFpfVariant()) != 0) {
            FPF_Operator pose;
            float share = m_sub6430.m_value140;
            Eva::EmVector turned = reinterpret_cast<const Eva::EmVector&>(m_sub6430.m_vec150);
            pose.Apply(this, fpf, 1, share, turned);
        }
    }
    m_flags54 &= ~0x80u;
}

// 0x1400c3ae0: 1 while nothing keeps the fighter from being told about a hit.
int Mob::Func0C3AE0() {
    if (MobStateFunc120650(m_sub11d0.m_state3f0) != 0 || static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) <= 2 ||
        (m_flags68 & 0xe) != 0 || Func0CFFE0() != 0) {
        return 0;
    }
    return 1;
}

// 0x1400ceae0: puts every field back to what a fighter starts with, and makes the helpers it lacks.
void Mob::vf14() {
    MobRelation* relation = m_bad_status.m_relation1e8;
    m_bad_status.m_relation1e8 = nullptr;
    vf15();
    m_bad_status.m_relation1e8 = relation;
    m_flags54 = 0;
    m_flags58 = 0;
    m_flags5c = 0;
    m_flags60 = 0;
    m_flags64 = 0;
    m_flags68 = 0;
    m_immune6c = 0;
    m_flags70 = 0;
    m_flags74 = 2;
    m_flags78 = 0x12;
    m_seconds7c = 0.0f;
    m_seconds80 = 0.0f;
    m_startFrame84 = 0;
    reinterpret_cast<unsigned __int64&>(m_pad0088[0]) = 0;
    DateTime date;
    _FILETIME now;
    GetTickTimeLocal(now);
    ConvertDateTime(now, date);
    m_rand090.SetSeed(((date.millisecond << 16) | date.second) + m_index44);
    m_rand0a0.SetSeed(m_index44);
    std::memset(&m_stats0b0, 0, sizeof(m_stats0b0));
    m_stats0b0 = g_mob_default_stats;
    m_obj3f0 = nullptr;
    MobSnapshot snapshot;
    m_snapshot400 = snapshot;
    m_files4d0 = nullptr;
    m_body4d8 = nullptr;
    m_owned4e0 = nullptr;
    m_state4e8 = nullptr;
    m_files4f0[0] = nullptr;
    m_files4f0[1] = nullptr;
    for (int i = 0; i < 9; ++i) {
        m_skillFiles500[i] = nullptr;
    }
    m_sequencer548 = nullptr;
    std::memset(m_skillSequencers550, 0, sizeof(m_skillSequencers550));
    std::memset(m_borrowedSequencers5b0, 0, sizeof(m_borrowedSequencers5b0));
    m_sequencer598 = nullptr;
    m_sequencer5a0 = nullptr;
    m_sequencer5a8 = nullptr;
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys != nullptr && reinterpret_cast<const int&>(m_pad004c[0]) == 0) {
        Common::PortraitManager* portraits = Common::PortraitManager::GetInstancePtr();
        if (portraits != nullptr) {
            m_portraitFrames9a0 = 0;
            m_sub6430.m_portraitWait114 = 0;
            for (int i = 0; i < 4; ++i) {
                m_portrait9a4[i] = portraits->CreatePortraitUnit(0);
                m_portrait9b4[i] = portraits->CreatePortraitUnit(1);
                sys->Func16BA60(m_index44);
                m_portrait9c4[i] = portraits->CreatePortraitUnit(2);
                m_sub6430.m_portraitState0e4[i][0] = 0;
                m_sub6430.m_portraitState0e4[i][1] = 0;
                m_sub6430.m_portraitState0e4[i][2] = 0;
            }
        }
    }
    if (m_obj9d8 == nullptr) {
        m_obj9d8 = reinterpret_cast<MobObj9D8*>(new (nullptr, -1, nullptr) MobNew9D8(this));
    }
    if (m_vfx9e0.m_obj10 == nullptr) {
        m_vfx9e0.m_obj10 = reinterpret_cast<MobVfx9F0*>(new (nullptr, -1, nullptr) MobNew9F0(this));
    }
    if (m_vfx9e0.m_obj18 == nullptr) {
        m_vfx9e0.m_obj18 = reinterpret_cast<MobVfx9F0*>(new (nullptr, -1, nullptr) MobNew9F8(this));
    }
    if (m_vfx9e0.m_obj20 == nullptr) {
        m_vfx9e0.m_obj20 = reinterpret_cast<MobVfxA00*>(new (nullptr, -1, nullptr) MobNewA00(this));
    }
    m_sub_a10.Func10D990();
    m_sub_a10.m_owner00 = this;
    m_sub_b10.Func1099C0();
    m_sub_b10.SetOwner(this);
    m_sub6430.m_value200 = 1;
    m_bad_status.Func104820();
    m_bad_status.SetOwner(this);
    if (m_bad_status.m_obj1f8 == nullptr) {
        m_bad_status.m_obj1f8 = reinterpret_cast<MobObj11A8*>(new (nullptr, -1, nullptr) MobNew11A8(this));
    }
    if (m_bad_status.m_obj200 == nullptr) {
        m_bad_status.m_obj200 = reinterpret_cast<MobObj11B0*>(new (nullptr, -1, nullptr) MobActionVibration());
    }
    if (m_bad_status.m_obj208 == nullptr) {
        m_bad_status.m_obj208 = reinterpret_cast<MobObj11B8*>(new (nullptr, -1, nullptr) MobNew11B8());
    }
    if (m_bad_status.m_obj210 == nullptr) {
        m_bad_status.m_obj210 = reinterpret_cast<MobObj11C0*>(new (nullptr, -1, nullptr) MobNew11C0(this));
    }
    reinterpret_cast<MobAction&>(m_sub11d0).m_mob10 = this;
    reinterpret_cast<MobAction*>(&m_sub11d0)->InitBacSlotTable();
    m_sub11d0.m_state3f0 = 0;
    m_sub11d0.m_previousState3f4 = 0;
    ResetMovement();
    for (int i = 0; i < 7; ++i) {
        m_motion1cb0[i] = 0.0f;
    }
    m_dir1cd0.Set(Eva::EmVector(0.0f, 0.0f, -1.0f, 0.0f));
    m_value1ce0 = 0.5f;
    m_value1ce4 = 0;
    m_value1ce8 = 0;
    if (m_body4d8 != nullptr) {
        m_body4d8->SetRotation(Eva::EmMathConst::qIdentity);
    }
    m_value1cec = 0;
    m_sub1cf0.Reset();
    m_sub1d04.Reset();
    m_sub1d04.m_splashFrames10 = 0;
    m_sub1d04.m_splashed14 = 0;
    m_sub1d04.m_value18 = 0.0f;
    m_sub1d04.m_value1c = 0x39;
    m_sub1d28.Clear();
    ResetDamageState();
    Func0E5260();
    m_knockOuts1fb8 = 0;
    m_knockOutSkill1fbc = -1;
    m_knockOutFlag1fc0 = 0;
    m_knockOutLast1fc4 = -1;
    m_knockedOutBy1fc8 = -1;
    m_knockOutLevel1fcc = 1;
    m_sub1fd0.Func10F740();
    m_sub1fd0.ClearRequest();
    for (MobSub1FD0::Slot& slot : m_sub1fd0.m_slots240) {
        slot.Clear();
    }
    m_sub1fd0.m_slot_count2e8 = 0;
    m_sub1fd0.m_id2ec = -1;
    m_sub1fd0.m_id2f0 = -1;
    m_flags64 &= ~3u;
    m_sub1fd0.m_value2f4 = 0;
    m_sub1fd0.m_breakTime2f8 = 0.0f;
    m_sub1fd0.m_breakTotal2fc = 0.0f;
    m_sub1fd0.m_track300 = 0;
    m_sub1fd0.m_damage304 = 0.0f;
    m_sub1fd0.m_value308 = 0;
    m_sub1fd0.m_id30c = -1;
    reinterpret_cast<int&>(m_sub1fd0.m_pad310[0]) = -1;
    m_sub1fd0.m_count314 = 0;
    m_sub1fd0.m_color318 = 0;
    m_sub1fd0.m_kind31c = -1;
    m_sub1fd0.m_value320 = 0;
    m_sub1fd0.m_value324 = 0;
    m_sub1fd0.m_partSet328 = -1;
    m_sub1fd0.m_restore32c = 0;
    Func01F580();
    m_unk2730 = 0;
    m_value2734 = 0;
    m_value2738 = 0;
    m_value273c = 0;
    m_netHit2740 = MobNetHit();
    m_netHit277c = MobNetHit();
    MobBattleSys* battle = g_mob_battle_sys;
    MobQuestSys* quest;
    if ((battle != nullptr && battle->IsGbbMode() != 0 && (quest = g_mob_quest_sys) != nullptr && m_controlKind50 == 3 &&
         battle->Func155E40() != 0 && (quest->m_flow908 == nullptr || quest->m_flow908->Func771DD0() == 0)) ||
        static_cast<unsigned int>(m_controlKind50) <= 1) {
        m_value27b8 = 0;
    } else {
        m_value27b8 = 3;
    }
    m_ultRequests27bc = 0;
    m_sendFlags27c0 = 0;
    reinterpret_cast<unsigned __int64&>(m_pad2870[0]) = 0;
    m_sub1fd0.m_event_id330 = -1;
    m_sub1fd0.m_value334 = 0;
    m_sub1fd0.m_stamina338 = 0.0f;
    m_sub1fd0.m_stamina33c = 0.0f;
    m_sub1fd0.m_value340 = 0;
    m_sub1fd0.m_value344 = 0;
    m_sub1fd0.m_value348 = 0;
    m_sub1fd0.m_value34c = 0;
    m_sub1fd0.m_reviveSlot350 = -1;
    m_sub2328.Clear();
    reinterpret_cast<short&>(m_sub2328.m_pad10[8]) = -1;
    reinterpret_cast<int&>(m_sub2328.m_pad10[0xc]) = 0;
    m_sub2328.m_scale20 = 1.0f;
    m_sub2328.m_scale24 = 1.0f;
    m_sub2328.m_scale28 = 1.0f;
    m_sub2328.m_value2c = 0;
    m_clash2710 = 0;
    m_clashIndex2714 = 0;
    m_clashPartner2718 = -1;
    m_value271c = 0;
    m_value2720 = 0;
    m_sendFlags2724 = 0;
    m_rateFrames2728 = 0;
    m_rateAfter272c = 1.0f;
    std::memset(m_lastSent27d4, 0, sizeof(m_lastSent27d4));
    if (g_mob_network != nullptr && g_mob_network->m_state18 == 1) {
        g_mob_network->Register(this, 1);
    }
    m_value2878 = 0;
    m_forcedState287c = -1;
    m_value2880 = 0;
    m_value2884 = 0;
    m_value2888 = 0;
    std::memset(m_values288c, 0, sizeof(m_values288c));
    m_value28c4 = 0;
    m_value28c8 = 0;
    m_value63e0 = -1;
    m_value63e4 = -1;
    m_value63e8 = 0.0f;
    m_sub63f0.m_flags28 = 0;
    m_phys_value641c = 0.0f;
    reinterpret_cast<int&>(m_pad6420[0]) = 0;
    m_sub6430.m_checked0d0 = 0;
    m_sub6430.m_altCancel0d4 = 0;
    m_sub6430.m_layer_mask = 0xffffffff;
    reinterpret_cast<int&>(m_sub6430.m_pad244[0]) = 0;
    m_sub6430.m_flag164 = 0;
    reinterpret_cast<unsigned int&>(m_pad6688[0]) = 0xffffffff;
}

// 0x1400d86e0: loads a skill into a slot from other character files.
void Mob::Func0D86E0(MobCharacterFiles* files, int slot, int id) {
    if (files == nullptr) {
        return;
    }
    m_files4d0 = files;
    m_sub11d0.m_sets50[slot] = files->Func113D40(slot + 5);
    MobState4E8* state = m_state4e8;
    state->m_commandsd58[slot] = m_files4d0->Func113D80(slot + 1);
    void* file = m_files4d0->Func113D90(slot + 2);
    if (static_cast<unsigned int>(slot) <= 8) {
        m_skillFiles500[slot] = file;
    }
    const Eva::EAN_HEADER* animations = m_files4d0->Func113D60(slot + 4);
    if (animations != nullptr) {
        if (m_skillSequencers550[slot] != nullptr) {
            delete m_skillSequencers550[slot];
            m_skillSequencers550[slot] = nullptr;
        }
        m_skillSequencers550[slot] = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
    }
    MobStatsB0::SkillData* data = MobFindSkillData(slot, id);
    MobStatsB0::Skill* skills = const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills());
    skills[slot].m_data00 = data;
    if (data != nullptr) {
        m_stats0b0.SetSkillRate(slot, static_cast<float>(data->m_percent10) * 0.01f);
    }
}

// 0x1400d9e10: works out the values of the fighter from what the player set up.
void Mob::Func0D9E10() {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return;
    }
    int index = m_index44;
    MobPlayerSetup setup;
    setup = *sys->GetSetup(index);
    MobLocalPlayers* players = sys->GetLocalPlayers();
    m_stats0b0.Func118470(setup.m_kind20, players, players->Func092930(index));
    int flag = setup.m_flags1c & 0x40;
    bool online = g_mob_online->GetSession()->IsOnline();
    int bonus = sys->m_subd5e0.Func1A27C0(index);
    if (bonus != 0) {
        m_stats0b0.m_value30c = sys->m_subd5e0.Func1A1530(index);
    }
    MobSetupResources* resources = static_cast<MobSetupResources*>(g_mob_resources);
    if (resources != nullptr) {
        resources->Func295890(&m_stats0b0, &setup, players, flag, online, bonus, players->Func092930(index));
    }
}

// 0x1400da420: loads the skills of another set of files; 1 when anything changed.
int Mob::Func0DA420(int set) {
    int changed = 0;
    for (int i = 0; i < 9; ++i) {
        if (i == 8) {
            continue;
        }
        int part = i + 12;
        if (static_cast<unsigned int>(part - 12) > 8) {
            continue;
        }
        int index = m_index44;
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys == nullptr || static_cast<unsigned int>(index) >= 14) {
            continue;
        }
        std::map<int, MobCharacterFiles*>& sets = sys->GetFileSets(index);
        std::map<int, MobCharacterFiles*>::iterator found = sets.find(set);
        if (found == sets.end()) {
            continue;
        }
        MobCharacterFiles* files = found->second;
        if (files == nullptr) {
            continue;
        }
        const MobPlayerSetup* setup = sys->GetSetup(index);
        int id = set == 4 ? setup->m_skills46[i] : setup->m_skills34[i];
        Func0D86E0(files, i, id);
        int loaded = 0;
        if (id >= 0) {
            if (MobSkillHasFile(id, 0x1000) != 0) {
                m_sub11d0.m_sets28[4] = files->Func113D40(4);
            }
            sys->Func157C90(index, i, MobSkillFunc262CA0(i, id, m_stats0b0.m_model0c));
            sys->Func157C60(index, i, MobSkillFunc262930(i, id, m_stats0b0.m_model0c));
            m_obj9d8->Func115D70();
            MobBody* body = m_body4d8;
            if (body != nullptr) {
                MobBcsFile* bcs = files->m_bcs00;
                if (bcs != nullptr) {
                    body->vf24(static_cast<short>(part), bcs->GetMotion(part));
                }
            }
            loaded = 1;
        }
        const MobCommandTable* commands = files->Func113D80(0);
        if (commands != nullptr && m_state4e8 != nullptr) {
            reinterpret_cast<Command*>(m_state4e8)->SetBaseBcm(reinterpret_cast<BcmFile*>(const_cast<MobCommandTable*>(commands)));
        }
        if (loaded != 0) {
            changed = 1;
        }
    }
    if (changed != 0) {
        reinterpret_cast<int&>(m_sub6430.m_pad0dc[0]) = set;
    }
    return changed;
}

// 0x1400de4c0: sends the state of the fighter to the other machines.
void Mob::vf04() {
    unsigned int flags = m_flags70;
    m_flags70 = flags & 0xfbefffff;
    MobNetwork* network = g_mob_network;
    if (network->Func1FDA40() == 0) {
        return;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys->Func156360() != 0) {
        return;
    }
    if ((flags & 0x100000) != 0 && static_cast<unsigned int>(GetControlKind()) > 1) {
        MobStateResponceData data = {};
        data.m_type00 = 0x22;
        data.m_subType01 = 0x26;
        data.m_index02 = static_cast<signed char>(GetIndex());
        if ((flags & 0x4000000) != 0) {
            data.m_sequence04 = 0;
        } else {
            data.m_sequence04 = m_net2740.m_sequence04;
        }
        data.m_session03 = static_cast<signed char>(g_mob_network->GetSession());
        CPacketMobStateResponce packet(&data);
        g_mob_network->SendTo(&packet, m_slot27cc, 0);
    }
    if ((m_flags78 & 0x40000) != 0 || sys->Func169CF0(m_index44) == 0 || sys->Func156120(nullptr) != 0 || IsRemoteKind()) {
        return;
    }
    int sequence = NextSequence();
    if ((m_flags70 & 0x10) != 0) {
        SendFinish(sequence);
        m_flags70 &= ~0x10u;
    }
    m_net277c = m_net2740;
    unsigned int bits = m_sendFlags27c0;
    m_net2740.m_flags34 = bits;
    m_net2740.m_index02 = static_cast<signed char>(GetIndex());
    m_net2740.m_sequence04 = sequence;
    m_net2740.m_slot3a = static_cast<signed char>(network->GetSession());
    m_net2740.m_pitch14 = MobAngleToShort(m_motion1cb0[3]);
    m_net2740.m_yaw16 = MobAngleToShort(m_motion1cb0[1]);
    m_net2740.m_target18 = -1;
    Mob* target = m_sub1fd0.m_target_mode164 <= 1u ? m_sub1fd0.m_target050 : nullptr;
    if (target != nullptr) {
        int index = target->GetIndex();
        m_net2740.m_target18 = static_cast<signed char>(index);
        int part = m_sub1fd0.m_value058;
        if (part >= 0) {
            m_net2740.m_target18 = static_cast<signed char>(index + part * 10);
        }
        m_net2740.m_flags34 = bits | 0x800000;
    } else {
        MobShotTarget* shot = reinterpret_cast<MobShotTarget*>(m_sub1fd0.Func10F420());
        if (shot != nullptr) {
            if (shot->vf14() != 0) {
                m_net2740.m_target18 = static_cast<signed char>(m_sub1fd0.Func10F430());
                m_net2740.m_flags34 |= 0x1000000;
            }
        } else if (m_sub1fd0.Func10F260() != nullptr) {
            m_net2740.m_target18 = static_cast<signed char>(m_sub1fd0.m_value0d8);
            m_net2740.m_flags34 |= 0x2000000;
        }
    }
    m_net2740.m_state19 = static_cast<unsigned char>(m_sub11d0.GetStateId());
    m_net2740.m_bacId1c = static_cast<short>(m_sub11d0.GetBacId());
    int time = m_sub11d0.m_value0d0;
    float frame = static_cast<float>(time & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(time >> 16);
    MobFloatsToHalves(&m_net2740.m_frame1e, &frame, 1);
    m_net2740.m_previousFrame20 = m_net2740.m_bacId1c != m_net277c.m_bacId1c ? m_net277c.m_frame1e : m_net277c.m_previousFrame20;
    m_net2740.m_actions1a = static_cast<unsigned short>(m_unk2730);
    if ((m_flags54 & 0x10) != 0) {
        m_net2740.m_flags34 |= 1;
    }
    if ((m_flags54 & 0x2000) != 0) {
        m_net2740.m_flags34 |= 2;
    }
    if ((m_flags54 & 0x8000) != 0) {
        m_net2740.m_flags34 |= 4;
    }
    if (Func0CFFE0() != 0) {
        m_net2740.m_flags34 |= 0x4000000;
    }
    unsigned int setup = m_stats0b0.m_flags00;
    if (MobIsMarked(setup) != 0) {
        m_net2740.m_flags34 |= 8;
    }
    if ((setup & 0x180) == 0x100) {
        m_net2740.m_flags34 |= 0x40000000;
    } else {
        m_net2740.m_flags34 &= ~0x40000000u;
    }
    if (m_sub11d0.m_state3f0 == 0x12 && reinterpret_cast<const int*>(m_sub11d0.m_states3f8[0x12])[0xc] != 0) {
        m_net2740.m_flags34 |= 0x10;
    }
    if ((m_flags54 & 0x400) != 0) {
        m_net2740.m_flags34 |= 0x20;
    }
    if ((m_flags54 & 0x800) != 0) {
        m_net2740.m_flags34 |= 0x40;
    }
    if ((m_flags70 & 0x200) != 0) {
        m_net2740.m_flags34 |= 0x200;
    } else if ((m_flags70 & 0x400) != 0) {
        m_net2740.m_flags34 |= 0x100;
    }
    m_flags70 &= ~0x600u;
    if ((m_flags64 & 0x10) != 0) {
        m_net2740.m_flags34 |= 0x400;
    }
    if ((~(m_flags78 >> 4) & 1) == 0) {
        m_net2740.m_flags34 |= 0x1000;
    } else {
        m_net2740.m_flags34 &= ~0x1000u;
    }
    if (vf65() == 1) {
        m_net2740.m_flags34 |= 0x2000;
    } else {
        m_net2740.m_flags34 &= ~0x2000u;
    }
    if ((m_flags70 & 0x100) != 0) {
        m_flags70 &= ~0x100u;
        m_net2740.m_flags34 |= 0x8000;
    }
    if (reinterpret_cast<const float&>(m_value1e38) > 0.0f) {
        m_net2740.m_flags34 |= 0x10000;
    }
    if (m_value1a50 != 0) {
        m_net2740.m_flags34 |= 0x20000;
    } else {
        m_net2740.m_flags34 |= 0x40000;
    }
    if ((m_flags54 & 0x1000) != 0) {
        m_net2740.m_flags34 |= 0x80000;
    }
    if (reinterpret_cast<MobAction&>(m_sub11d0).m_unk10c != 0) {
        m_net2740.m_flags34 |= 0x100000;
    }
    if (reinterpret_cast<MobAction&>(m_sub11d0).m_loopActive128 != 0) {
        m_net2740.m_flags34 |= 0x10000000;
    }
    if ((m_flags70 & 0x4000) != 0) {
        m_net2740.m_flags34 |= 0x200000;
    }
    if ((m_vfx9e0.m_obj10->m_flags10 & 1) != 0 || (m_vfx9e0.m_obj18->m_flags10 & 1) != 0) {
        m_net2740.m_flags34 |= 0x400000;
    }
    Eva::EmVector pos = GetPos();
    MobFloatsToHalves(&m_net2740.m_pos08[0], &pos.x, 1);
    MobFloatsToHalves(&m_net2740.m_pos08[1], &pos.y, 1);
    MobFloatsToHalves(&m_net2740.m_pos08[2], &pos.z, 1);
    MobFloatsToHalves(&m_net2740.m_velocity0e[0], &m_velocity1a90.x, 1);
    MobFloatsToHalves(&m_net2740.m_velocity0e[1], &m_velocity1a90.y, 1);
    MobFloatsToHalves(&m_net2740.m_velocity0e[2], &m_velocity1a90.z, 1);
    MobFloatsToHalves(&m_net2740.m_rate32, &m_value1eb0, 1);
    m_net2740.m_replays38 = static_cast<unsigned short>(reinterpret_cast<MobAction&>(m_sub11d0).m_replayCount100);
    if (m_sub11d0.m_state3f0 == 0x12) {
        const MobCommandRun& run = reinterpret_cast<const MobCommandRun&>(*m_state4e8);
        if (run.m_entryeb0 != nullptr) {
            const void* table = run.m_tableea8 != nullptr ? run.m_tableea8 : run.m_based50;
            m_net2740.m_command22 = MobCommandIndex(table, run.m_entryeb0);
        }
    } else if (vf62() != 0) {
        m_net2740.m_command22 = reinterpret_cast<const short&>(m_sub2328.m_pad10[8]);
    }
    m_net2740.m_health24 = m_stats0b0.m_value50;
    m_net2740.m_value2c = 0;
    MobFloatsToHalves(&m_net2740.m_ki2a, &m_stats0b0.m_ki05c, 1);
    if (m_mode40 == 1) {
        Func0BCC20(&m_net2740);
    } else if (m_mode40 == 2) {
        Func0BCC20Of2(&m_net2740);
    } else if (m_mode40 == 3) {
        Func0BB260(&m_net2740);
    } else {
        MobFloatsToHalves(&m_net2740.m_value2c, &m_stats0b0.m_hp0bc, 1);
    }
    if (vf62() != 0 && (m_sub1fd0.m_value34c != 0 || m_sub1fd0.m_value340 != 0)) {
        MobFloatsToHalves(&m_net2740.m_stamina2e, &m_sub1fd0.m_stamina338, 1);
        m_net2740.m_flags34 |= 0x8000000;
    }
    if (m_sub1fd0.m_value340 != 0) {
        m_net2740.m_flags34 |= 0x20000000;
    }
    m_net2740.m_combo30 = m_comboCount1e8c > 100 ? 100 : static_cast<unsigned char>(m_comboCount1e8c);
    m_net2740.m_status3b = m_bad_status.m_hook1f0 != nullptr ? MobHookGetKind(m_bad_status.m_hook1f0) : 0xff;
    m_net2740.m_team31 = static_cast<unsigned char>(m_sub1fd0.GetEventId());
    m_net2740.m_value29 = m_sub6430.m_flag164;
    Func0E6460(&m_net2740, 0, 6);
    if ((m_flags70 & 4) != 0) {
        if (!IsRemoteKind()) {
            MobStatusUpData data;
            data.m_pad03 = 0;
            data.m_type00 = 0x22;
            data.m_subType01 = 0x28;
            data.m_index02 = static_cast<signed char>(GetIndex());
            data.m_sequence04 = sequence;
            data.m_ki08 = m_stats0b0.m_ki05c;
            data.m_value0c = m_stats0b0.m_base78;
            data.m_value10 = m_stats0b0.m_base7c;
            data.m_stamina14 = m_stats0b0.m_hp0bc;
            CPacketMobStatusUp packet(&data);
            g_mob_network->Send(&packet, 3, 1);
        }
        m_flags70 &= ~4u;
    }
    if ((m_flags70 & 0x20) != 0) {
        if (!IsRemoteKind() && MobIsInBattle(m_link1e20[0]) != 0) {
            MobBattleSys* battle = g_mob_battle_sys;
            if (battle != nullptr && g_mob_network != nullptr) {
                MobStateJustGuardData data;
                data.m_pad03 = 0;
                data.m_type00 = 0x22;
                data.m_subType01 = 0x2a;
                data.m_sequence04 = sequence;
                data.m_index02 = static_cast<signed char>(GetIndex());
                data.m_by08 = static_cast<short>(m_link1e20[0]->GetIndex());
                data.m_flags0a = m_sendFlags2724;
                unsigned int own = g_mob_network->m_session50;
                unsigned int count = MobNetwork::Func1FD890();
                for (unsigned int session = 0; session < count; ++session) {
                    if (session != own && battle->Func156210(own, session) != 0) {
                        CPacketMobStateJustGuard packet(&data);
                        g_mob_network->SendTo(&packet, session, 1);
                    }
                }
                m_sendFlags2724 = 0;
            }
        }
        m_flags70 &= ~0x20u;
    }
    if ((m_flags70 & 0x40) != 0) {
        if (!IsRemoteKind()) {
            MobBattleSys* battle = g_mob_battle_sys;
            if (battle != nullptr && g_mob_network != nullptr) {
                MobStateDokabakiData data;
                data.m_pad03 = 0;
                data.m_type00 = 0x22;
                data.m_subType01 = 0x2b;
                data.m_sequence04 = sequence;
                data.m_index02 = static_cast<signed char>(GetIndex());
                data.m_value08 = static_cast<short>(m_clashPartner2718);
                data.m_session0a = static_cast<short>(g_mob_network->GetSession());
                unsigned int own = g_mob_network->m_session50;
                unsigned int count = MobNetwork::Func1FD890();
                for (unsigned int session = 0; session < count; ++session) {
                    if (session != own && battle->Func156210(own, session) != 0) {
                        CPacketMobStateDokabaki packet(&data);
                        g_mob_network->SendTo(&packet, session, 1);
                    }
                }
            }
        }
        m_flags70 &= ~0x40u;
    }
    if ((m_flags70 & 0x400000) != 0) {
        if (!IsRemoteKind()) {
            MobBattleSys* battle = g_mob_battle_sys;
            MobNetwork* net = g_mob_network;
            if (battle != nullptr && net != nullptr) {
                unsigned int own = net->m_session50;
                unsigned int count = MobNetwork::Func1FD890();
                MobStatePlayerRaidHypnoDamageBreakData data = {};
                data.m_type00 = 0x22;
                data.m_subType01 = 0x2c;
                data.m_sequence04 = sequence;
                data.m_index02 = static_cast<signed char>(GetIndex());
                data.m_mob08 = static_cast<short>(GetIndex());
                for (unsigned int session = 0; session < count; ++session) {
                    if (session != own && battle->Func156210(own, session) != 0) {
                        CPacketMobStatePlayerRaidHypnoDamageBreak packet(&data);
                        g_mob_network->SendTo(&packet, session, 1);
                    }
                }
            }
        }
        m_flags70 &= ~0x400000u;
    }
    if ((m_flags70 & 0x1000000) != 0) {
        if (!IsRemoteKind()) {
            MobBattleSys* battle = g_mob_battle_sys;
            MobNetwork* net = g_mob_network;
            if (battle != nullptr && net != nullptr) {
                unsigned int own = net->m_session50;
                unsigned int count = MobNetwork::Func1FD890();
                MobStateTimeStopDamageData data;
                data.m_pad03 = 0;
                data.m_type00 = 0x22;
                data.m_subType01 = 0x2d;
                data.m_sequence04 = sequence;
                data.m_index02 = static_cast<signed char>(GetIndex());
                data.m_mob08 = static_cast<short>(GetIndex());
                data.m_value0a = static_cast<short>(GetValue6690());
                for (unsigned int session = 0; session < count; ++session) {
                    if (session != own && battle->Func156210(own, session) != 0) {
                        CPacketMobStateTimeStopDamage packet(&data);
                        g_mob_network->SendTo(&packet, session, 1);
                    }
                }
            }
        }
        m_flags70 &= ~0x1000000u;
    }
    SendDamageStats(sequence);
    m_sendFlags27c0 = 0;
}

// 0x1400e6460: sends the state to each machine as often as it needs it: whole, as a difference or in short.
void Mob::Func0E6460(const void* state, int arg2, int options) {
    if (m_sendWait27c4 == 0) {
        return;
    }
    unsigned int count = MobNetwork::Func1FD890();
    int whole = 0;
    for (unsigned int session = 0; session < count; ++session) {
        int linked = g_mob_battle_sys->Func156210(g_mob_network->m_session50, session);
        Mob* other = g_mob_battle_sys->GetMob(session);
        if (other != nullptr) {
            MobQuestCastSlots* cast = reinterpret_cast<MobQuestCastSlots*>(MobFindQuestChara(other));
            if (cast != nullptr && cast->vf77(session) == 0) {
                linked = 0;
            }
        }
        int important = 0;
        // As the difference to the last state the machine has; 0 when that does not work.
        auto sendDelta = [&]() -> int {
            int base = m_bases2850[session];
            if (base == 0) {
                return 0;
            }
            MobStateList& states = reinterpret_cast<MobStateList&>(m_list2840);
            MobStateList::iterator found = states.begin();
            for (; found != states.end(); ++found) {
                if ((*found)->m_head.m_sequence04 == base) {
                    break;
                }
            }
            if (found == states.end()) {
                return 0;
            }
            MobNetStateDelta delta;
            delta.Make(&m_netHit2740, found->get());
            CPacketMobStateDelta packet(&delta, delta.GetSize());
            if (packet.vf01() == 0) {
                return 0;
            }
            g_mob_network->SendTo(&packet, session, important);
            return 1;
        };
        if (session == g_mob_network->m_session50 || MobNetwork::Func1FDA90(session) == 0) {
            continue;
        }
        // Milliseconds between two of them.
        unsigned int interval = 30;
        if (static_cast<unsigned int>(m_value2738) > 1) {
            int kind = m_sub11d0.m_state3f0;
            if (kind == 1 || kind == 9 || kind == 13) {
                float speed = std::sqrt(LengthSquared(m_vec1ad0));
                if (speed <= 0.01f) {
                    interval = 150;
                }
            }
        }
        if (linked == 0) {
            interval = 300;
        }
        if (g_mob_send_interval != interval) {
            g_mob_send_interval = interval;
        }
        unsigned int time = timeGetTime();
        if (time - m_lastSent27d4[session] < interval && interval != 30) {
            continue;
        }
        m_lastSent27d4[session] = time;
        int send = 1;
        int brief = 0;
        if (m_net2740.m_bacId1c != m_net277c.m_bacId1c) {
            important = 1;
        } else if ((m_net2740.m_flags34 & 0x8000) != 0) {
            important = 1;
            m_net2740.m_flags34 |= 0x8000;
        } else if (m_lastSent27d4[session] >= interval) {
            m_lastSent27d4[session] = 0;
        } else {
            continue;
        }
        if ((options & 1) != 0) {
            send = linked != 0;
        } else if ((options & 2) != 0) {
            MobQuestSys* quest = g_mob_quest_sys;
            if (quest->IsRule3() != 0) {
                switch (GetControlKind()) {
                case 1:
                case 3: {
                    Mob* target = GetTargetPlayer();
                    if (target != nullptr) {
                        int cast = GetQuestCastValue();
                        if (target->GetQuestCastValue() != cast) {
                            send = 0;
                        }
                    }
                    break;
                }
                }
            }
            if (linked == 0) {
                if ((options & 4) != 0) {
                    switch (GetControlKind()) {
                    case 1:
                    case 3: {
                        unsigned int index = m_index44;
                        if (index >= static_cast<unsigned int>(MobQuestFunc816010())) {
                            const MobQuestChara* chara = MobFindQuestChara(this);
                            if (chara != nullptr && (chara->m_flags304 & 0x100) == 0) {
                                send = 0;
                            }
                        }
                        break;
                    }
                    }
                }
                brief = 1;
            }
        }
        if (m_net2740.m_health24 > 0.0f && m_net277c.m_health24 <= 0.0f) {
            send = 0;
        }
        if (m_net2740.m_health24 <= 0.0f && m_net277c.m_health24 > 0.0f) {
            continue;
        }
        if (send == 0) {
            continue;
        }
        if (brief != 0) {
            MobNetStateBrief data;
            data.Fill(&m_netHit2740);
            CPacketMobStateLite packet(&data);
            g_mob_network->SendTo(&packet, session, 0);
            m_bases2850[session] = 0;
        } else {
            whole = 1;
            if (sendDelta() == 0) {
                MobNetHit copy = m_netHit2740;
                CPacketMobState packet(&copy);
                g_mob_network->SendTo(&packet, session, important);
            }
        }
    }
    if (whole != 0) {
        reinterpret_cast<MobStateList&>(m_list2840).push_back(std::unique_ptr<MobNetHit>(new (nullptr, -1, nullptr) MobNetHit(m_netHit2740)));
        if (reinterpret_cast<MobStateList&>(m_list2840).size() > 600) {
            reinterpret_cast<MobStateList&>(m_list2840).pop_front();
        }
    }
}

// 0x1400c01b0: gives the motion number 5 of one fighter's files to the body of another.
void MobShareMotion::Share(int from, int to) {
    MobBattleSys* sys = *m_sys;
    Mob* source = static_cast<unsigned int>(from) < 14 ? sys->m_mobs3a58[from] : nullptr;
    if (source == nullptr || source->m_files4d0 == nullptr) {
        return;
    }
    MobBcsFile* bcs = source->m_files4d0->m_bcs00;
    if (bcs == nullptr) {
        return;
    }
    void* motion = bcs->GetMotion(5);
    if (motion == nullptr) {
        return;
    }
    Mob* target = static_cast<unsigned int>(to) < 14 ? (*m_sys)->m_mobs3a58[to] : nullptr;
    if (target != nullptr && target->m_body4d8 != nullptr) {
        target->m_body4d8->vf24(static_cast<short>(from + 0x19), motion);
    }
}

// 0x1400c8390: finds the record of a skill by its short name, or null.
const MobUltMotions* MobFindUltMotions(const void* table, const void* skill) {
    struct Table {
        unsigned char m_pad00[0x08];
        short m_count08;
        unsigned char m_pad0a[0x06];
        int m_offset10;
    };
    const Table* header = static_cast<const Table*>(table);
    const MobUltMotions* records = reinterpret_cast<const MobUltMotions*>(static_cast<const char*>(table) + header->m_offset10);
    if (skill == nullptr) {
        return nullptr;
    }
    int count = header->m_count08;
    for (int i = 0; i < count; ++i) {
        const MobUltMotions* record = &records[i];
        if (std::strcmp(record->m_code00, static_cast<const char*>(skill)) == 0) {
            return record;
        }
    }
    return nullptr;
}

inline float FixedToFloat(int value) {
    return static_cast<float>(value & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(value >> 16);
}
inline float MobLengthSquared(const Eva::EmVector& v) {
    return v.y * v.y + v.x * v.x + v.z * v.z;
}
inline void MobNormalize(Eva::EmVector* v, float length) {
    if (length != 0.0f) {
        *v = *v * (1.0f / length);
    }
}
// A bad status, the bit that keeps it away and the state it puts the fighter in (GUESS: names).
struct MobStatusRow {
    int m_status00;
    unsigned int m_flag04;
    int m_state08;
};
extern const MobStatusRow g_mob_status_rows[6];  // dat_140f6c450

inline int MobIsWorldEffect(short id) {
    return id == 103 || id == 104 || id == 113 || id == 114 || id == 123 || id == 124 || id == 133 || id == 134 ||
           id == 143 || id == 144 || id == 153 || id == 154 || id == 163 || id == 164 || id == 173 || id == 174;
}

__forceinline int Mob::IsAnswered(const MobHitRecord* record) const {
    if (record->m_shot60 != nullptr) {
        switch (record->m_skillSlot80) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (m_sub6430.m_counter20c.m_super04 != 0) {
                return 1;
            }
            break;
        case 4:
        case 5:
            if (m_sub6430.m_counter20c.m_ultimate08 != 0) {
                return 1;
            }
            break;
        }
    }
    int kind = record->m_kindb0;
    return kind == 0x2e || kind == 0x2f || kind == 0x30 || kind == 0x34 || kind == 0x35 || kind == 0x36 ||
           kind == 0x37 || kind == 0x38 || kind == 0x39 || kind == 0x3a || kind == 0x3b || kind == 0x3c ||
           kind == 0x3d || kind == 0x3e || kind == 0x3f || kind == 0x6e || kind == 0x74 || kind == 0x75 ||
           kind == 0x76 || kind == 0xfa || kind == 0xfb || kind == 0xfc || kind == 0xfd || kind == 0xfe ||
           kind == 0xff || kind == 0x104;
}

inline void Mob::PlayStatusCameraEffect(MobVfxSystem2* effects, int id, Mob* owner, const Mob* watched, const Eva::EmVector& pos) {
    MobCameraEffectParam param;
    param.m_owner08 = &owner->m_vfx9e0;
    param.m_screen38 = 0;
    param.m_value3c = -1;
    param.m_id00 = id;
    param.m_value10 = -1;
    param.m_pos20 = pos;
    param.m_value30 = 0;
    if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func155F80() != 0) {
        unsigned int screens = 1;
        Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
        if (pass != nullptr) {
            Common::GameRenderPassStateMgr* state = pass->GetGRPStateMgr();
            if (state != nullptr) {
                screens = state->GetRenderingScreenNum();
            }
        }
        param.m_screen38 = static_cast<unsigned int>(watched->m_index44) % screens;
    }
    effects->Play(&param);
}

// 0x1400c1bc0: puts the last state that came from another machine on the fighter.
void Mob::Func0C1BC0() {
    // Without a new one, only the changes the last one asked for are undone.
    if (m_value273c == 0) {
        if ((m_flags70 & 0x40000) == 0) {
            return;
        }
        if ((m_flags70 & 0x2000000) != 0) {
            m_stats0b0.m_factor0d8 = 0.0f;
            m_flags70 &= 0xfdfbffff;
        }
        if ((m_flags70 & 0x10000000) == 0) {
            return;
        }
        m_flags70 &= 0xe7ffffff;
        m_stats0b0.m_value33c = 1;
        return;
    }
    if (IgnoresHit(reinterpret_cast<const MobHitSource*>(m_pad2740)) != 0) {
        DropNetState();
        return;
    }
    if (!IsRemoteKind()) {
        return;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys->Func155E40() != 0 || (sys->Func155F70() != 0 && sys->Func155E60() != 0)) {
        DropNetState();
        return;
    }
    MobQuestSys* quest = g_mob_quest_sys;
    if (quest != nullptr && sys->IsGbbMode() != 0 && quest->Func80F3C0(m_net2740.m_slot3a, this, 0) == 0) {
        DropNetState();
        return;
    }
    int received = m_value273c;
    m_flags70 |= 0x80000;
    if ((m_flags70 & 0x40000) != 0) {
        if ((m_net2740.m_flags34 & 8) == 0) {
            m_stats0b0.m_factor0d8 = 0.0f;
            m_flags70 &= ~0x40000u;
        } else if ((m_flags70 & 0x8000000) != 0 && (m_net2740.m_flags34 & 0x40000000) == 0) {
            m_stats0b0.m_value33c = 1;
            m_flags70 &= ~0x8000000u;
        }
    }
    if ((m_net2740.m_flags34 & 8) != 0) {
        m_flags70 |= 0x40000;
    }
    if ((m_net2740.m_flags34 & 0x40000000) != 0) {
        m_flags70 |= 0x8000000;
    } else {
        m_flags70 &= ~0x8000000u;
    }
    if ((m_net2740.m_flags34 & 0x800) != 0) {
        g_shotManager14157f960->Update(this, 0);
        g_mob_vfx_system->Func963930(&m_vfx9e0, 0xffffffff, -1);
    }

    m_sub1fd0.Func10F740();
    signed char aimed = m_net2740.m_target18;
    MobBattleSys* battle = g_mob_battle_sys;
    if (aimed >= 0 && battle != nullptr) {
        if ((m_net2740.m_flags34 & 0x800000) != 0) {
            signed char part = static_cast<signed char>(aimed / 10);
            signed char index = static_cast<signed char>(aimed - part * 10);
            Mob* target = static_cast<unsigned char>(index) < 14 ? battle->m_mobs3a58[index] : nullptr;
            MobAimAt(this, target, part);
        } else if ((m_net2740.m_flags34 & 0x1000000) != 0) {
            int index = aimed;
            if (static_cast<unsigned char>(aimed) < 8) {
                MobRide* object = battle->GetRide(aimed);
                if (object != nullptr && object->vf14() != 0) {
                    int& current = reinterpret_cast<int&>(m_sub1fd0.m_pad05c[0x0c]);
                    if (current < 0 || index != current) {
                        m_sub1fd0.m_target_mode164 = 4;
                        reinterpret_cast<MobRide*&>(m_sub1fd0.m_pad05c[0x04]) = object;
                        current = index;
                    }
                }
            }
        } else if ((m_net2740.m_flags34 & 0x2000000) != 0) {
            m_sub1fd0.m_value0d8 = aimed;
        }
    }
    ApplyYaw(static_cast<float>(static_cast<unsigned short>(m_net2740.m_yaw16)) * (6.2831855f / 65536.0f), 0);
    SetPitch(static_cast<float>(static_cast<unsigned short>(m_net2740.m_pitch14)) * (6.2831855f / 65536.0f), 0);

    // Start what the other machine started.
    int keepTime = (m_net2740.m_flags34 >> 21) & 1;
    int usePrevious = 0;
    float frame = HalfToFloat(m_net2740.m_frame1e);
    float previous;
    if (keepTime == 0 && static_cast<unsigned short>(m_net2740.m_bacId1c) != m_sub11d0.m_bacId0b8 &&
        static_cast<unsigned short>(m_net277c.m_bacId1c) == m_sub11d0.m_bacId0b8 &&
        (previous = HalfToFloat(m_net2740.m_previousFrame20), static_cast<int>(previous * 65536.0f) > m_sub11d0.m_value0d0)) {
        // The action before went on for longer there; let it run on.
        frame = previous;
        usePrevious = 1;
        if (Action().m_unk10c != 0) {
            Action().m_unk10c = 0;
            Action().m_replayCount100 = -1;
        }
    } else {
        if (m_net2740.m_actions1a > static_cast<unsigned int>(m_unk2730) && m_net2740.m_state19 != 0x3b) {
            if (m_net2740.m_state19 == 0x12) {
                GetCommand()->ClearHoldCancelState();
            }
            m_unk2730 = m_net2740.m_actions1a;
            ChangeState(m_net2740.m_state19);
            if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 2 &&
                static_cast<unsigned short>(m_net2740.m_bacId1c) == m_sub11d0.m_bacId0b8) {
                PlayAction(static_cast<unsigned short>(m_net2740.m_bacId1c));
            }
        }
        int bacId = static_cast<unsigned short>(m_net2740.m_bacId1c);
        if (bacId != m_sub11d0.m_bacId0b8) {
            if (keepTime != 0) {
                ReplaceAction(bacId);
            } else {
                PlayAction(bacId);
            }
            unsigned short started = static_cast<unsigned short>(m_net2740.m_bacId1c);
            if (started >= 3 && started <= 6 && m_body4d8 != nullptr) {
                MobBodyAnim* anim = m_body4d8->vf104(-1);
                if (anim != nullptr) {
                    float from = 0.0f;
                    float seconds = 0.05f;
                    MobFuncBDC80(&from, &seconds);
                    anim->m_value7c = from;
                    anim->m_value44 = seconds;
                }
            }
        }
    }

    // Run a little faster or slower until both machines show the same frame.
    if (m_sub11d0.m_value0d0 != -1 && static_cast<unsigned short>(m_net2740.m_bacId1c) == m_sub11d0.m_bacId0b8 && m_body4d8 != nullptr &&
        static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 2) {
        MobBody* body = m_body4d8;
        float mine = FixedToFloat(m_sub11d0.m_value0d0);
        float sent = HalfToFloat(usePrevious != 0 ? m_net2740.m_previousFrame20 : m_net2740.m_frame1e);
        if (Action().IsReplayActive() != 0 || static_cast<short>(m_net2740.m_replays38) > 0) {
            float first = -1.0f;
            float last = -1.0f;
            if (Action().IsReplayActive() != 0) {
                first = FixedToFloat(Action().m_replayStart104);
                last = FixedToFloat(Action().m_replayFrame108);
            } else {
                if (m_sub11d0.m_value114 != -1) {
                    first = FixedToFloat(m_sub11d0.m_value114);
                    last = FixedToFloat(m_sub11d0.m_value118);
                } else {
                    MobBodyAnim* anim = body->vf104(-1);
                    if (anim != nullptr) {
                        first = anim->m_first34;
                        last = anim->m_last38;
                    }
                }
                const unsigned short* entry = reinterpret_cast<const unsigned short*>(Action().m_curAnimD8);
                if (entry != nullptr) {
                    int start = entry[0];
                    if (Action().m_curAnimD8 != Action().m_firstAnimE0) {
                        if (Action().m_curAnimD8 == Action().m_lastAnimE8) {
                            start -= entry[8];
                        } else {
                            start -= Action().m_curAnimStartD4;
                        }
                    }
                    first += static_cast<float>(start);
                    last += static_cast<float>(start);
                }
            }
            int theirs = static_cast<short>(m_net2740.m_replays38);
            int ours = Action().m_replayCount100;
            if (ours > theirs) {
                mine += static_cast<float>(ours - theirs) * (last - first);
            } else if (ours < theirs) {
                sent += static_cast<float>(theirs - ours) * (last - first);
            }
        }
        int steps;
        if (sent > mine) {
            float behind = static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2b) > 2 ? (sent - mine) * (1.0f / 60.0f) : 0.0f;
            reinterpret_cast<float&>(m_value2834) = behind;
            steps = m_value2810 - 1;
            if (steps <= 0) {
                steps = 0;
            }
        } else if (sent > 0.0f && sent < mine) {
            steps = m_value2810 + 1 < 100 ? m_value2810 + 1 : 100;
        } else {
            steps = m_value2810 - 1;
            if (steps <= 0) {
                steps = 0;
            }
        }
        m_value2810 = steps;
        m_value2814 = 1.0f - static_cast<float>(steps) * 0.01f;
    }
    MobVfx9F0* trail = m_vfx9e0.m_obj10;
    if ((trail->m_flags10 & 1) != 0 && trail->m_frame18 != -1 && frame > FixedToFloat(trail->m_frame18) && (m_net2740.m_flags34 & 0x400000) == 0) {
        trail->Reset();
    }
    MobVfx9F0* trail2 = reinterpret_cast<MobVfx9F0*>(m_vfx9e0.m_obj18);
    if ((trail2->m_flags10 & 1) != 0 && trail2->m_frame18 != -1 && frame > FixedToFloat(trail2->m_frame18) && (m_net2740.m_flags34 & 0x400000) == 0) {
        trail2->Reset();
    }
    if (m_body4d8 != nullptr && m_body4d8->vf104(-1) != nullptr && Action().m_unk10c != 0 && m_sub11d0.m_value114 != -1 &&
        frame > FixedToFloat(m_sub11d0.m_value114) && (m_net2740.m_flags34 & 0x100000) == 0) {
        m_flags70 |= 0x8000;
    }
    if (m_body4d8 != nullptr && m_body4d8->vf104(-1) != nullptr && Action().m_loopActive128 != 0 && Action().m_loopStart12c != -1 &&
        frame > FixedToFloat(Action().m_loopStart12c) && (m_net2740.m_flags34 & 0x10000000) == 0) {
        m_flags70 |= 0x800000;
    }

    if ((m_net2740.m_flags34 & 1) != 0) {
        SetAirborne();
    } else {
        SetGrounded();
    }
    m_flags70 |= 1;
    if ((m_net2740.m_flags34 & 0x400) != 0) {
        m_flags64 |= 0x10;
        if (m_value28c4 == 0 && g_mob_battle_stats->Func179E90(m_index44) != 0) {
            m_value28c4 = 1;
        }
    } else {
        m_flags64 &= ~0x10u;
    }
    int locked = m_net2740.m_flags34 & 0x1000;
    if (locked != 0) {
        m_flags78 |= 0x10;
    } else {
        m_flags78 &= ~0x10u;
    }
    GetCommand()->SetControlEnabled(locked == 0);
    if (sys->Func156210(g_mob_network->m_session50, m_index44) == 1) {
        if ((m_net2740.m_flags34 & 0x2000) != 0) {
            if (vf65() == 0) {
                vf63();
            }
        } else if (vf65() == 1) {
            vf64(0);
        }
    }
    float speed = HalfToFloat(m_net2740.m_rate32);
    if (speed > 0.0f) {
        SetMoveSpeed(60.0f, speed);
    } else {
        SetMoveSpeed(-1.0f, -1.0f);
    }
    if ((m_net2740.m_flags34 & 2) != 0) {
        if (m_value1ea8 < 60.0f) {
            m_value1ea8 = 60.0f;
        }
        m_flags54 |= 0x8000;
    } else {
        m_value1ea8 = -1.0f;
    }
    if ((m_net2740.m_flags34 & 4) != 0) {
        m_flags54 |= 0x8000;
    }
    if ((m_net2740.m_flags34 & 0x4000000) != 0) {
        StartStaminaBreak(-1.0f, 0);
        float most = m_stats0b0.m_factor0c0;
        float left = m_stats0b0.m_hp0bc;
        if (m_mode40 == 1) {
            most = reinterpret_cast<const float*>(this)[0x6728 / 4];
            left = reinterpret_cast<const float*>(this)[0x672c / 4];
        } else if (m_mode40 == 2) {
            Func0BC420();
            Func0BC430();
        }
        if (most > 0.0f) {
            m_sub1fd0.m_breakTime2f8 = (1.0f - left / most) * m_sub1fd0.m_breakTotal2fc;
        }
    } else {
        if (m_mode40 == 2) {
            Func0BC410();
        }
        m_sub1fd0.m_breakTime2f8 = 0.0f;
        m_sub1fd0.m_breakTotal2fc = 0.0f;
    }
    if ((m_net2740.m_flags34 & 0x20) != 0) {
        m_flags54 |= 0x400;
    }
    if ((m_net2740.m_flags34 & 0x40) != 0) {
        m_flags54 |= 0x800;
    }
    if (m_sub11d0.m_state3f0 == 0x12) {
        Command* command = GetCommand();
        command->ForceBcmEntryIfAllowed(m_net2740.m_command22, Action().GetActiveSkillSlot());
    } else if (vf62() != 0 && vf65() == 0) {
        m_sub2328.m_time1c = g_mob_command_time;
        m_sub2328.m_command18 = m_net2740.m_command22;
    }
    if (received != 2) {
        m_flags54 |= 4;
    }
    m_comboCount1e8c = m_net2740.m_combo30;
    if (m_comboCount1e8c == 0) {
        m_comboMob1e90 = nullptr;
    }
    Timer1e38(0) = (m_net2740.m_flags34 & 0x10000) != 0 ? 60.0f : 0.0f;
    if ((m_net2740.m_flags34 & 0x20000) != 0) {
        m_flags70 = (m_flags70 & ~0x1000u) | 0x800;
    }
    if ((m_net2740.m_flags34 & 0x40000) != 0) {
        m_flags70 = (m_flags70 & ~0x800u) | 0x1000;
    }
    if ((m_net2740.m_flags34 & 0x80000) != 0) {
        m_flags54 |= 0x1000;
    } else {
        m_flags54 &= ~0x1000u;
    }
    if (m_bad_status.m_hook1f0 != nullptr) {
        switch (GetControlKind()) {
        case 1:
        case 3:
            if (IsRemoteKind()) {
                signed char value = static_cast<signed char>(m_net2740.m_status3b);
                if (value >= 0) {
                    m_bad_status.m_hook1f0->Func070090(value);
                }
            }
            break;
        }
    }
}

// 0x1400e1c30: shows the effects of a bad status that a hit gives.
void Mob::Func0E1C30(const MobHitRecord* record, const MobStatusEffects* effects) {
    Eva::EmVector pos = *reinterpret_cast<const Eva::EmVector*>(record->m_pad00);
    Eva::EmCamera* camera = reinterpret_cast<MobPortraitCameras*>(g_mob_mode_gate)->GetMainCamera();
    float floor = (m_owned4e0 != nullptr ? m_owned4e0->m_groundHeightb0 : 0.0f) + 0.6f;
    if (pos.y < floor) {
        pos.y = floor;
    }
    // A little to a random side as the camera sees it, then towards the camera.
    const Eva::EmVector& interest = camera->GetInterest();
    Eva::EmVector view = camera->GetPosition() - interest;
    float length = std::sqrt(view.y * view.y + view.x * view.x + view.z * view.z);
    if (length != 0.0f) {
        view = view * (1.0f / length);
    }
    const Eva::EmVector& up = camera->GetUpVector();
    Eva::EmVector side(up.z * view.y - up.y * view.z, up.x * view.z - up.z * view.x, up.y * view.x - up.x * view.y, view.w);
    float shift = m_rand090.GetFlt() * 0.5f - 0.25f;
    Eva::EmVector offset;
    offset.y = m_rand090.GetFlt() * 0.5f - 0.25f;
    offset.x = shift;
    offset.z = shift;
    offset.w = 1.0f;
    pos = pos + offset * side;
    Eva::EmVector way = reinterpret_cast<MobPortraitCameras*>(g_mob_mode_gate)->GetMainCamera()->GetPosition() - pos;
    length = std::sqrt(way.y * way.y + way.x * way.x + way.z * way.z);
    if (length != 0.0f) {
        way = way * (1.0f / length);
    }
    if (m_mode40 == 1 || m_mode40 == 2) {
        way = way * Eva::EmVector(1.0f, 1.0f, 1.0f, 1.0f);
    } else {
        way = way * Eva::EmVector(0.5f, 0.5f, 0.5f, 0.5f);
    }
    way.y = 0.0f;
    pos = pos + way;
    pos.w = 1.0f;

    MobVfxSystem* vfx = g_mob_vfx_system;
    for (int i = 0; i < 3; ++i) {
        if (effects->m_entries10[i].m_effect00 < 0) {
            continue;
        }
        MobVfxParam param;
        param.m_owner08 = &m_vfx9e0;
        param.m_dir20 = *reinterpret_cast<const Eva::EmVector*>(record->m_pos10);
        param.m_pos10 = pos;
        param.m_effectId00 = effects->m_entries10[i].m_effect00;
        param.m_value58 = 4;
        if (effects->m_entries10[i].m_place04 == 0) {
            if (effects->m_entries10[i].m_bone02 <= 0 && MobIsWorldEffect(effects->m_entries10[i].m_effect00)) {
                param.m_value58 = 0;
            }
            // Three strengths, by the health that is left.
            if (effects->m_entries10[i].m_effect00 == 0x14 || effects->m_entries10[i].m_effect00 == 0x15) {
                float percent = 0.0f;
                if (m_stats0b0.m_factor0c0 > 0.0f) {
                    percent = m_stats0b0.m_hp0bc / m_stats0b0.m_factor0c0 * 100.0f;
                }
                param.m_effectId00 += percent > 50.0f ? 0 : percent > 25.0f ? 0x23 : 0x25;
            }
        } else if (effects->m_entries10[i].m_place04 == 6) {
            if (record->m_other48 != nullptr && record->m_skillSlot80 != -1) {
                const MobStatsB0::SkillData* skill = record->m_other48->m_stats0b0.GetSkills()[record->m_skillSlot80].m_data00;
                if (skill != nullptr && std::strcmp(skill->m_code00, "LFO") == 0 && effects->m_entries10[i].m_effect00 == 0x14) {
                    param.m_value58 = 0;
                }
            }
        }

        int status = effects->m_status00;
        switch (status) {
        case 0x0e:
        case 0x0f:
        case 0x10:
        case 0x11:
        case 0x1f:
            break;
        case 0x20:
            param.m_effectId00 = IsAnswered(record) ? 0x33 : 0x32;
            Func0C3B90(0x20);
            vfx->Play(&param, 0, 6, 0, -1, -1);
            break;
        case 0x21:
            Func0C3B90(status);
            param.m_effectId00 = 0x46;
            vfx->Play(&param, 0, 6, 0, -1, -1);
            break;
        default: {
            for (int k = 0; k < 3; ++k) {
                m_arr28d0[k].Func10B1F0(status);
            }
            int show = 1;
            if (effects->m_status00 == 3) {
                if (static_cast<unsigned int>(vf77(-1) - 0x11) <= 2 && effects->m_entries10[i].m_place04 == 7 && effects->m_entries10[i].m_bone02 == 0x15e) {
                    show = 0;
                }
                if ((m_immune6c & 1) != 0 && effects->m_entries10[i].m_place04 == 7 && effects->m_entries10[i].m_bone02 == 0x15e) {
                    show = 0;
                }
            }
            if (show != 0) {
                vfx->Play(&param, effects->m_entries10[i].m_place04, effects->m_entries10[i].m_bone02, 0, -1, -1);
            }
            break;
        }
        }

        for (int k = 0; k < 6; ++k) {
            const MobStatusRow& row = g_mob_status_rows[k];
            if (effects->m_status00 != row.m_status00) {
                continue;
            }
            if ((m_immune6c & row.m_flag04) != 0) {
                vfx->Play(&param, effects->m_entries10[i].m_place04, effects->m_entries10[i].m_bone02, 1, -1, -1);
            }
            int state = m_sub11d0.m_state3f0;
            if (state == 0x28 && effects->m_status00 == 0x0e) {
                continue;
            }
            if (state == row.m_state08 && effects->m_status00 == row.m_status00) {
                m_arr28d0[i].Func10B1F0(effects->m_status00);
                m_arr28d0[i].Func10B320(effects->m_status00, param, effects->m_entries10[i].m_place04, effects->m_entries10[i].m_bone02);
                int started = effects->m_status00;
                for (int n = 0; n < 3; ++n) {
                    MobSub13B0& other = m_arr28d0[n];
                    if (i >= 0 && i == n) {
                        continue;
                    }
                    if (other.Func10B2C0(started) == 0 && other.Func10B280(started) == 0) {
                        other.Func10B3C0(started);
                    }
                }
            } else {
                m_arr28d0[i].Func10B320(effects->m_status00, param, effects->m_entries10[i].m_place04, effects->m_entries10[i].m_bone02);
            }
        }
    }

    // The camera effects, for the player that lands the hit and the one that takes it.
    MobBattleSys* sys = g_mob_battle_sys;
    MobVfxSystem2* cameraEffects = g_mob_vfx_system2;
    if (effects->m_cameraEffect6c >= 0 && record->m_other48 != nullptr &&
        sys->GetLocalPlayers()->Func92050() == record->m_other48->m_index44) {
        PlayStatusCameraEffect(cameraEffects, effects->m_cameraEffect6c, record->m_other48, record->m_mob40, pos);
    }
    if (effects->m_cameraEffect6e >= 0 && g_mob_battle_sys != nullptr && g_mob_battle_sys->IsLocalPlayer(m_index44)) {
        PlayStatusCameraEffect(cameraEffects, effects->m_cameraEffect6e, this, record->m_mob40, pos);
    }
}

// 0x1400e2f80: puts the fighter somewhere else at once, `velocity` away from another fighter or a point.
void Mob::Func0E2F80(unsigned int flags, const Eva::EmVector* velocity) {
    // Where a fighter is, or where its own machine last had it.
    struct WarpPos {
        Eva::EmVector operator()(Mob* mob) const {
            Eva::EmVector pos = Eva::EmMathConst::vW;
            if (static_cast<unsigned int>(mob->GetControlKind()) > 1 && mob->IsReplayed()) {
                Eva::EmVector sent = Eva::EmMathConst::vW;
                HalfToVector(&sent, mob->m_net2740.m_pos08);
                pos = sent;
            } else {
                pos = mob->m_snapshot400.m_pos00;
            }
            return pos;
        }
    } warpPos;
    int toPoint = 0;
    if ((flags & 0x1000) == 0) {
        if (!(static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1 && m_sub1fd0.m_target050 != nullptr) &&
            m_sub1fd0.Func10F260() == nullptr && m_sub1fd0.Func10F420() == nullptr && m_sub1fd0.Func10F310() == nullptr) {
            Mob* found = MobFindTarget(this);
            MobAimAt(this, found, -1);
            m_sub1fd0.m_value170 = found != nullptr && found != this ? 1 : 0;
        }
        if (!(static_cast<unsigned int>(m_sub1fd0.m_target_mode164) <= 1 && m_sub1fd0.m_target050 != nullptr)) {
            if ((flags & 0x10000) == 0 || g_mob_quest_sys == nullptr || IsVfxState6() == 0 || m_sub1fd0.Func10F260() == nullptr) {
                return;
            }
            toPoint = 1;
        }
    }
    MobBattleSys* sys = g_mob_battle_sys;
    Eva::EmVector start = Eva::EmMathConst::vW;  // the way from here to `pos` has to be free
    Eva::EmVector pos = Eva::EmMathConst::vW;
    Eva::EmVector offset = *velocity;
    Eva::EmVector before = m_snapshot400.m_pos00;
    if (toPoint != 0) {
        const MobLockOnTarget* point = static_cast<const MobLockOnTarget*>(m_sub1fd0.Func10F260());
        if (point != nullptr) {
            start = point->m_posd0;
            Eva::EmMatrix place = Eva::EmMathConst::mIdentity;
            if ((flags & 0x300) != 0) {
                Eva::EmVector ahead(0.0f, 0.0f, -1.0f, 1.0f);
                Eva::EmVector way = m_snapshot400.m_pos00 - start;
                if (MobLengthSquared(way) > 0.0f) {
                    way.y = 0.0f;
                    MobNormalize(&way, std::sqrt(way.x * way.x + way.z * way.z));
                    Eva::EmVector turn;
                    MobQuatBetween(&turn, &ahead, &way);
                    MobQuatToMatrix(&place, &turn);
                }
            }
            pos = point->m_posd0 + MobTransform(offset, place);
            LeaveGround();
        } else {
            pos = m_snapshot400.m_pos00;
        }
    } else {
        Mob* target = m_sub1fd0.GetTarget();
        if (target != nullptr) {
            start = warpPos(target);
        }
        if ((flags & 0x2000) != 0) {
            // The next opponent in turn becomes the target.
            std::vector<Mob*> others;
            if (sys != nullptr) {
                for (int i = 0; i < 14; ++i) {
                    Mob* mob = MobGetByIndex(i);
                    if (mob != nullptr && MobIsInBattle(mob) != 0 && mob->m_index44 != m_index44 && (mob->m_flags78 & 0x10) == 0 &&
                        mob->vf65() == 0 && sys->Func156480(mob->m_index44, m_index44) == 0 &&
                        sys->Func156210(mob->m_index44, m_index44) != 0) {
                        others.push_back(mob);
                    }
                }
            }
            if (others.size() >= 2) {
                if (m_value1b80 >= 0) {
                    target = MobGetByIndex(m_value1b80);
                    MobAimAt(this, target, 0);
                }
                if (target != nullptr) {
                    int index = 0;
                    for (Mob* mob : others) {
                        if (mob->m_index44 == target->m_index44) {
                            int next = index + 1 < static_cast<int>(others.size()) ? index + 1 : 0;
                            m_value1b80 = others.at(next)->m_index44;
                            break;
                        }
                        ++index;
                    }
                }
            }
        }
        if ((flags & 0x40) != 0) {
            // Beside the fighter that the target aims at.
            Mob* aimed = m_sub1fd0.GetTarget();
            target = static_cast<unsigned int>(aimed->m_sub1fd0.m_target_mode164) <= 1 ? aimed->m_sub1fd0.m_target050 : nullptr;
            if (target == nullptr || target == this) {
                target = m_sub1fd0.GetTarget();
            }
            pos = warpPos(target);
            Eva::EmVector way;
            float length = 0.0f;
            if (target != m_sub1fd0.GetTarget()) {
                Mob* from = m_sub1fd0.GetTarget();
                way = warpPos(target) - from->m_snapshot400.m_pos00;
                length = MobLengthSquared(way);
            }
            if (length > 0.0f) {
                MobNormalize(&way, std::sqrt(length));
                const Eva::EmVector& up = Eva::EmMathConst::vUp;
                Eva::EmVector side(way.z * up.y - way.y * up.z, way.x * up.z - way.z * up.x, way.y * up.x - way.x * up.y, up.w);
                Eva::EmVector moved = side * offset.x + way * offset.z;
                offset = Eva::EmVector(moved.x, offset.y + moved.y, moved.z, moved.w);
            } else {
                offset = MobTransform(offset, target->m_snapshot400.m_rotation70);
            }
            pos = pos + offset;
            if ((m_sub1fd0.GetTarget()->m_flags54 & 0x30) != 0 || (target->m_flags54 & 0x30) != 0) {
                LeaveGround();
            } else if ((m_flags54 & 0x30) == 0) {
                SetGrounded();
            }
        } else if ((flags & 0x1000) != 0) {
            // Beside the partner that is farthest away, once.
            if (m_value1b7c != 0) {
                return;
            }
            target = this;
            float farthest = 0.0f;
            for (int i = 0; i < 14; ++i) {
                Mob* mob = MobGetByIndex(i);
                if (mob != nullptr && MobIsInBattle(mob) != 0 && mob->m_index44 != m_index44 && (mob->m_flags78 & 0x10) == 0 &&
                    mob->vf65() == 0 && sys != nullptr && sys->Func156480(mob->m_index44, m_index44) != 0) {
                    float distance = std::sqrt(MobLengthSquared(mob->m_pos1a70 - m_pos1a70));
                    if (distance > farthest) {
                        farthest = distance;
                        target = mob;
                    }
                }
            }
            if (target == nullptr || target == this) {
                target = this;
            }
            start = warpPos(target);
            pos = start + MobTransform(offset, target->m_snapshot400.m_rotation70);
            m_value1b7c = 1;
            if ((target->m_flags54 & 0x30) != 0) {
                LeaveGround();
            } else if ((m_flags54 & 0x30) == 0) {
                SetGrounded();
            }
        } else if ((flags & 0x4000) != 0) {
            pos = Eva::EmMathConst::vW + offset;
            if ((m_flags54 & 0x30) != 0) {
                LeaveGround();
            } else {
                SetGrounded();
            }
        } else if (target != nullptr) {
            Eva::EmMatrix place = target->m_snapshot400.m_rotation70;
            if ((flags & 0x100) != 0) {
                Eva::EmVector ahead(0.0f, 0.0f, -1.0f, 1.0f);
                Eva::EmVector way = m_snapshot400.m_pos00 - warpPos(target);
                if (MobLengthSquared(way) > 0.0f) {
                    way.y = 0.0f;
                    MobNormalize(&way, std::sqrt(way.x * way.x + way.z * way.z));
                    Eva::EmVector turn;
                    MobQuatBetween(&turn, &ahead, &way);
                    MobQuatToMatrix(&place, &turn);
                }
            } else if ((flags & 0x200) != 0) {
                Eva::EmVector ahead(0.0f, 0.0f, -1.0f, 1.0f);
                Eva::EmVector way = target->m_snapshot400.m_previous10 - warpPos(target);
                float length = MobLengthSquared(way);
                if (length > 0.0f) {
                    MobNormalize(&way, std::sqrt(length));
                    Eva::EmVector turn;
                    MobQuatBetween(&turn, &ahead, &way);
                    MobQuatToMatrix(&place, &turn);
                }
            }
            pos = warpPos(target) + MobTransform(offset, place);
            SetAirborneOrGrounded((target->m_flags54 & 0x30) != 0);
            if (target->m_mode40 == 1 || target->m_mode40 == 2) {
                pos = m_snapshot400.m_pos00;
            }
        } else {
            pos = m_snapshot400.m_pos00;
        }

        // Keep all points above the ground.
        PhysVarChar* physics = target != nullptr ? target->m_owned4e0 : m_owned4e0;
        if (physics != nullptr) {
            float ground = physics->m_groundHeightb0;
            if (start.y <= ground) {
                start.y = ground + 0.01f;
            }
            if (pos.y <= ground) {
                pos.y = ground + 0.01f;
            }
            float ceiling = physics->m_ceilingHeightb4;
            if (ceiling < physics->GetPos().y + 200.0f * 0.95f && before.y <= ground) {
                before.y = ground + 0.01f;
            }
        }
    }

    // Stop before a wall on the way; the new place may touch another one.
    int blocked = 0;
    for (int i = 0; i < 5; ++i) {
        Eva::EmVector from = start;
        Eva::EmVector to = pos;
        Eva::EmVector normal = Eva::EmMathConst::vW;
        float share = 0.0f;
        blocked = MobBodyCastRay(m_owned4e0->GetBody(), &from, &to, 0x1f, nullptr, &normal, &share);
        if (blocked == 0) {
            break;
        }
        if (share > 0.0f) {
            pos = (to - from) * (share * 0.9f) + from + normal * m_stats0b0.m_height254;
        } else {
            float away = m_stats0b0.m_radius250 * 0.5f;
            if (away > m_stats0b0.m_height254) {
                away = m_stats0b0.m_height254;
            }
            pos = normal * away + from;
        }
    }
    // The edge of the stage must not lie between the old place and the new one.
    {
        std::vector<MobWorldHit> hits;
        void* world = g_mob_physics != nullptr ? GetMobPhysWorld() : nullptr;
        if (world != nullptr) {
            MobWorldCastAll(world, &before, &pos, 0x1f, &hits);
        }
        for (const MobWorldHit& hit : hits) {
            if (hit.m_layer54 == 3) {
                blocked = 1;
            }
        }
    }
    if (blocked != 0) {
        return;
    }
    SetPos(&pos, 0);
}

// The slot the command file of a skill is in, -1 for none.
__forceinline int Mob::FindCommandSlot(const BcmFile* file) {
    int slot = -1;
    for (int i = 0; i < 9; ++i) {
        if (file == GetCommand()->m_skillBcmD58[i]) {
            slot = i;
            break;
        }
    }
    return slot;
}
__forceinline const MobLink* Mob::FindLinkEntry(int slot) const {
    for (const MobLink* link = m_sub1d40.m_begin; link != m_sub1d40.m_end; ++link) {
        if (link->m_id == slot) {
            return link;
        }
    }
    return nullptr;
}
// The prices of the combined attacks (GUESS: names).
struct MobPriceFile {
    struct Price {
        unsigned short m_kind00;  // 0 ki, 1 health, 2 stamina
        short m_amount02;
    };
    const Price* GetPrices() const {
        return reinterpret_cast<const Price*>(reinterpret_cast<const unsigned char*>(this) + m_offset0c);
    }
    unsigned char m_pad00[0x0c];
    int m_offset0c;
};
// Distances of a fighter's attacks (GUESS: names).
struct MobReach {
    unsigned char m_pad00[0x38];
    float m_near38;
    unsigned char m_pad3c[0x0c];
    float m_far48;
    float m_nearBig4c;  // from a very large fighter
};

// 0x1400c4bf0: whether the fighter may use an entry of its command list now.
int Mob::vf57(BcmFile* file, BcmEntry* entry, int slot, int arg4, int arg5) {
    if (entry == nullptr) {
        return 0;
    }
    switch (entry->m_model6c) {
    case 1:
        if ((m_stats0b0.m_flags00 & 1) == 0) {
            return 0;
        }
        break;
    case 2:
        if (m_stats0b0.m_model0c != 0x64) {
            return 0;
        }
        break;
    case 3:
        if (m_stats0b0.m_model0c != 0x65) {
            return 0;
        }
        break;
    case 4:
        if (m_stats0b0.m_model0c != 0x66) {
            return 0;
        }
        break;
    case 5:
        if (m_stats0b0.m_model0c != 0x67) {
            return 0;
        }
        break;
    case 6:
        if (m_stats0b0.m_model0c != 0x68) {
            return 0;
        }
        break;
    case 7:
        if (m_stats0b0.m_model0c != 0x69) {
            return 0;
        }
        break;
    case 8:
        if (m_stats0b0.m_model0c != 0x6a) {
            return 0;
        }
        break;
    case 9:
        if (m_stats0b0.m_model0c != 0x6b) {
            return 0;
        }
        break;
    }
    if ((m_flags54 & 0x2000) != 0 && arg5 != 0 && entry->m_buttonMask08 != 0x8000 && arg4 == 0) {
        return 0;
    }
    unsigned int flags = entry->m_cancelFlags18;
    unsigned int more = entry->m_flags68;

    // Only on the ground or only in the air, unless more of the entry follows.
    if ((file == nullptr || file->ResolveOffset(entry->m_loopOffset38) == nullptr) && (flags & 3) != 0) {
        int airborne = IsAirborne(reinterpret_cast<const MobActionRef*>(entry));
        if ((flags & 1) != 0 && airborne != 0) {
            return 0;
        }
        if ((flags & 2) != 0 && airborne == 0) {
            return 0;
        }
    }
    if ((flags & 0x40004) != 0) {
        if ((Func0C8B00() & 0x10) != 0 || IsTouchingGround() == 0) {
            if ((Func0C8B00() & 0x10) == 0 || IsTouchingGround() == 0) {
                return 0;
            }
        }
    }
    if (g_mob_battle_sys != nullptr) {
        Mob* target = GetAimed();
        if (target != nullptr && g_mob_battle_sys->Func156480(m_index44, target->m_index44) == 0 && (more & 6) != 0) {
            if ((target->Func0C8B00() & 0x10) != 0 || target->IsTouchingGround() == 0) {
                if ((target->Func0C8B00() & 0x10) == 0 || target->IsTouchingGround() == 0) {
                    return 0;
                }
            }
        }
    }

    // The combined attacks take their price from a file: ki, health or stamina.
    int priced = 0;
    unsigned short priceKind;
    float price;
    if (entry->m_receiverType4c == 11 || entry->m_receiverType4c == 12) {
        if (MobFunc120520(this) == 0) {
            const MobPriceFile* prices = reinterpret_cast<const MobPriceFile*>(g_mob_files->Func113D60(2));
            if (prices != nullptr && prices->GetPrices() != nullptr) {
                priced = 1;
                if (entry->m_receiverType4c == 11) {
                    priceKind = prices->GetPrices()[0].m_kind00;
                    price = static_cast<float>(prices->GetPrices()[0].m_amount02);
                } else {
                    priceKind = prices->GetPrices()[1].m_kind00;
                    price = static_cast<float>(prices->GetPrices()[1].m_amount02);
                }
            }
        }
        int stage = GetQuestCastValue();
        if (stage < 0 && g_mob_battle_sys != nullptr) {
            stage = g_mob_battle_sys->GetGoal()->m_stage928;
        }
        if (stage == 7) {
            return 0;
        }
        if (m_sub6430.m_value200 == 0) {
            return 0;
        }
        if (g_mob_battle_sys != nullptr && g_mob_battle_sys->GetLocalPlayers()->Func092800() != 0 && MobFunc818520(m_index44) != 0) {
            return 0;
        }
        MobBattleSys* sys = g_mob_battle_sys;
        if (sys != nullptr) {
            for (int i = 0; i < 14; ++i) {
                Mob* mob = sys->GetMob(i);
                if (mob != nullptr && std::strcmp(reinterpret_cast<const char*>(mob->m_obj3f0) + 4, "DM2") == 0) {
                    return 0;
                }
            }
        }
    }

    // A state that is asked for already cannot be asked for again.
    if ((m_flags5c & 8) != 0 && m_sub11d0.m_state3f0 == 0x1a && entry->m_receiverType4c == 5) {
        return 0;
    }
    if ((m_flags5c & 0x100) != 0 && m_sub11d0.m_state3f0 == 0x1b && entry->m_receiverType4c == 5) {
        return 0;
    }
    if (IsLowHealthFlag10() != 0 && m_sub11d0.m_state3f0 == 0x1c && entry->m_receiverType4c == 5) {
        return 0;
    }
    if (IsLowHealthFlag200() != 0 && m_sub11d0.m_state3f0 == 0x1d && entry->m_receiverType4c == 5) {
        return 0;
    }
    if ((m_flags5c & 0x1000) != 0 && m_sub11d0.m_state3f0 == 0x1e && entry->m_receiverType4c == 5) {
        return 0;
    }

    // What it costs: ki, health and stamina.
    int awoken = 0;
    if (slot > -1) {
        awoken = slot == 8;
    } else if ((entry->m_buttonMask08 & 0x4000) != 0) {
        awoken = 1;
    }
    int freeKi = 0;
    if (g_mob_battle_sys != nullptr) {
        freeKi = g_mob_battle_sys->Func155E80();
    }
    if (((m_flags58 & 0x20000) == 0 || awoken != 0) && freeKi == 0) {
        if (priced != 0) {
            if (priceKind == 0 && price > 0.0f && price > m_stats0b0.m_ki05c) {
                return 0;
            }
        } else {
            if (entry->m_kiCost40 != 0) {
                float cost = static_cast<float>(entry->m_kiCost40);
                if (cost < 0.0f || cost > m_stats0b0.m_ki05c) {
                    return 0;
                }
            }
            short limit = entry->m_kiLimit5c;
            if (limit != 0) {
                // Needs at least so much ki, or with a negative number at most.
                if (limit > 0) {
                    if (m_stats0b0.m_ki05c < static_cast<float>(limit)) {
                        return 0;
                    }
                } else if (m_stats0b0.m_ki05c > static_cast<float>(-limit)) {
                    return 0;
                }
            }
        }
    }
    if ((m_flags58 & 0x40000) == 0) {
        if (priced != 0) {
            if (priceKind == 1 && price > 0.0f && price >= m_stats0b0.m_value50) {
                return 0;
            }
        } else {
            if (entry->m_healthCost42 != 0 && static_cast<float>(entry->m_healthCost42) >= m_stats0b0.m_value50) {
                return 0;
            }
            short limit = entry->m_healthLimit50;
            if (limit != 0) {
                if (limit > 0) {
                    if (static_cast<float>(limit) > m_stats0b0.m_value50) {
                        return 0;
                    }
                } else if (static_cast<float>(-limit) < m_stats0b0.m_value50) {
                    return 0;
                }
            } else if (entry->m_healthRate60 != 0.0f) {
                float rate = MobFunc0C90D0(&m_stats0b0) * 0.01f;
                if (entry->m_healthRate60 > 0.0f) {
                    if (rate < entry->m_healthRate60) {
                        return 0;
                    }
                } else if (rate > -entry->m_healthRate60) {
                    return 0;
                }
            }
        }
    }
    float scale = 1.0f;
    if ((m_flags58 & 0x80000) == 0) {
        float cost = static_cast<float>(entry->m_staminaCost54);
        if (entry->m_buttonMask08 != 0x8000) {
            MobBattleObj4AB8* rules = MobGetBattleObj4AB8();
            if (rules != nullptr) {
                scale = rules->Func64FE0(this);
            }
        }
        if (priced != 0) {
            cost = priceKind == 2 ? price : 0.0f;
        }
        cost *= scale;
        if (cost > 0.0f && (cost >= m_stats0b0.m_hp0bc || Func0CFFE0() != 0)) {
            return 0;
        }
    }
    if (Timer1e38(4) > 0.0f && entry->m_receiverType4c == 7) {
        return 0;
    }
    if (m_sub11d0.m_state3f0 == 0x34) {
        if (entry->m_receiverType4c == 7) {
            if (m_value1f40 == 0 && m_value1f38 != 0 && m_value1f3c <= 0.0f) {
                return 0;
            }
        } else if ((m_value1f38 == 0 || m_value1f3c > 0.0f) && m_value1f40 != 0) {
            return 0;
        }
    }

    // The fighter the skill is linked to.
    if ((more & 8) != 0 && (flags & 0x18) != 0) {
        const MobLink* link = FindLinkEntry(GetSkillSlot());
        if (link == nullptr) {
            return 0;
        }
        Mob* mob = link->m_mob;
        if (mob == nullptr) {
            return 0;
        }
        if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func156480(m_index44, mob->m_index44) != 0) {
            return 0;
        }
        if (static_cast<unsigned int>(mob->m_sub11d0.m_state3f0 - 0x2c) > 1) {
            return 0;
        }
    }
    if ((more & 0x10) != 0 && (m_flags60 & 0x40000) == 0) {
        return 0;
    }
    if ((flags & 0x40000000) != 0 && (flags & 0x18) != 0 && FindLinkEntry(GetSkillSlot()) == nullptr) {
        return 0;
    }
    if ((flags & 0x18) == 0x18) {
        if ((m_flags54 & 0x10000) == 0 && (m_flags54 & 0x80000000) == 0 && (m_flags54 & 0x20000) == 0 && (m_flags5c & 0x4000) == 0) {
            return 0;
        }
    } else if ((flags & 8) != 0) {
        if ((m_flags54 & 0x10000) == 0 && (m_flags54 & 0x80000000) == 0 && (m_flags5c & 0x4000) == 0) {
            return 0;
        }
    } else if ((flags & 0x10) != 0 && (m_flags54 & 0x20000) == 0) {
        return 0;
    }
    if ((flags & 0x200000) != 0 && (m_flags58 & 0x1000000) == 0) {
        return 0;
    }
    if ((flags & 0x100000) != 0) {
        Mob* target = GetAimed();
        if (target == nullptr || MobStateFunc120BB0(target->m_sub11d0.m_state3f0) == 0) {
            return 0;
        }
    }

    // The distance to the target: 0x40 far, 0x20 near, 0x80000 not too far.
    if ((flags & 0x80020) == 0 || (flags & 0x40) == 0) {
        if (GetAimed() != nullptr || m_sub1fd0.Func10F260() != nullptr) {
            float nearBy = 4.0f;
            float farOff = 4.0f;
            const MobReach* reach = reinterpret_cast<const MobReach*>(Action().m_bacSlots28[4]);
            if (reach != nullptr) {
                nearBy = reach->m_near38;
                farOff = reach->m_far48;
                Mob* target = GetAimed();
                if (target != nullptr && (target->m_mode40 == 1 || target->m_mode40 == 2)) {
                    nearBy = reach->m_nearBig4c;
                }
            }
            nearBy *= nearBy;
            farOff *= farOff;
            Eva::EmVector from = Eva::EmMathConst::vW;
            Eva::EmVector to;
            MobGetTargetPos(&m_sub1fd0, &to);
            if (m_body4d8 != nullptr) {
                m_body4d8->vf66(&from, 1);
            }
            Mob* target = GetAimed();
            if (target != nullptr && (target->m_mode40 == 0 || target->m_mode40 == 3) && m_sub1fd0.m_kind31c != 0xc &&
                target->m_sub1fd0.m_kind31c != 0xc) {
                from = m_pos1a70;
                to = target->m_pos1a70;
            }
            float distance = MobLengthSquared(from - to);
            if ((flags & 0x40) != 0) {
                if (distance <= nearBy) {
                    return 0;
                }
            } else if ((flags & 0x20) != 0) {
                if (distance > nearBy) {
                    return 0;
                }
            } else if ((flags & 0x80000) != 0 && distance > farOff) {
                return 0;
            }
        } else if ((flags & 0x20) != 0 || (flags & 0x80000) != 0) {
            return 0;
        }
    }

    // Only while transformed, or only while not.
    if ((flags & 0x180) != 0x180) {
        if ((flags & 0x80) != 0 && (m_stats0b0.m_flags00 & 0x10) != 0) {
            return 0;
        }
        if ((flags & 0x100) != 0) {
            if ((m_stats0b0.m_flags00 & 0x10) == 0) {
                return 0;
            }
            int own = FindCommandSlot(file);
            short level = entry->m_formLevel64;
            if (level > 0) {
                int next = 0;
                int last = 0;
                int later = 0;
                if (own > -1) {
                    const MobStatsB0::SkillData* data = m_stats0b0.GetSkills()[own].m_data00;
                    if (data != nullptr) {
                        next = level + data->m_firstKind3a;
                        later = data->m_firstKind3a < m_sub1fd0.m_kind31c;
                        last = data->m_firstKind3a + data->m_count3c;
                    }
                }
                // The game compares the result of the comparison above, not the kind.
                if (next <= m_sub1fd0.m_kind31c && later <= m_sub1fd0.m_kind31c && m_sub1fd0.m_kind31c < last) {
                    return 0;
                }
            }
            if (entry->m_form66 > -1 && m_sub1fd0.m_kind31c != entry->m_form66) {
                return 0;
            }
        }
    }
    if ((flags & 0x200) != 0 && (m_flags64 & 1) == 0) {
        return 0;
    }
    if ((flags & 0x400) != 0 && (m_flags58 & 1) != 0) {
        return 0;
    }
    if ((flags & 0x800) != 0 && (m_flags58 & 2) != 0) {
        return 0;
    }
    if ((flags & 0x1000) != 0) {
        int frame = static_cast<short>(MobActionGetFrame(&Action()) >> 16);
        if ((m_flags54 & 0x80000) == 0 || Action().IsInCancelWindow(0x10, frame) == 0) {
            return 0;
        }
    }
    if ((flags & 0x10000) != 0 && (m_flags54 & 0x20000000) == 0) {
        return 0;
    }
    if ((flags & 0x20000) != 0 && (m_flags54 & 0x40000000) == 0) {
        return 0;
    }
    if ((flags & 0x400000) != 0) {
        Mob* target = GetAimed();
        if (target == nullptr) {
            return 0;
        }
        if (g_mob_battle_sys != nullptr && g_mob_battle_sys->Func156480(m_index44, target->m_index44) != 0) {
            return 0;
        }
    }
    if ((more & 0x20) != 0 && m_sub1fd0.Func10F260() == nullptr) {
        return 0;
    }
    if ((flags & 0x800000) != 0 && (m_flags58 & 0x4000000) != 0) {
        return 0;
    }

    // Only while shots of the skill are out, or only while there are none.
    if ((flags & 0x1000000) != 0) {
        int own = FindCommandSlot(file);
        if (own <= -1) {
            return 0;
        }
        const MobStatsB0::SkillData* data = m_stats0b0.GetSkills()[own].m_data00;
        if (entry->m_value2e == 3) {
            int type = -1;
            int id = 0;
            int level = 0;
            if (data != nullptr) {
                type = data->GetType();
                id = static_cast<short>(data->m_id0a);
                level = MobGetSkillLevel(this, id, data->GetKind());
            }
            Shot::Manager* shots = g_shotManager14157f960;
            int count = shots->CountActiveByOwner(type, id, this);
            int ready = 0;
            for (int i = 0; i < count; ++i) {
                if (static_cast<unsigned int>(shots->FindActor(type, id, this, i)->vf32() - 0x15) <= 0xb) {
                    ++ready;
                }
            }
            if (type != 5) {
                return 0;
            }
            if (id != 0x461 && id != 0x94e) {
                return 0;
            }
            if (ready < (level <= 3 ? 1 : (level >= 8 ? 3 : 2))) {
                return 0;
            }
        } else {
            const std::vector<Shot::IActor*>& actors = reinterpret_cast<const std::vector<Shot::IActor*>*>(m_vec18a0)[own];
            if (actors.size() == 0) {
                return 0;
            }
            int type = -1;
            int id = 0;
            if (data != nullptr) {
                type = data->GetType();
                id = static_cast<short>(data->m_id0a);
            }
            if (type != actors[0]->vf30()) {
                return 0;
            }
            if (id != actors.at(0)->vf31()) {
                return 0;
            }
        }
    } else if (entry->m_value2e == 3) {
        int own = FindCommandSlot(file);
        int type = -1;
        int id = 0;
        if (own != -1) {
            const MobStatsB0::SkillData* data = m_stats0b0.GetSkills()[own].m_data00;
            if (data != nullptr) {
                type = data->GetType();
                id = static_cast<short>(data->m_id0a);
            }
        }
        // Small, middle or large, by the last two digits of the action.
        int size = 0;
        int action = entry->m_bacId20 % 100;
        int ground[3] = {60, 30, 0};
        int air[3] = {65, 35, 5};
        for (int i = 0; i < 3; ++i) {
            if (action == ground[i] || action == air[i]) {
                size = i;
                break;
            }
        }
        Shot::Manager* shots = g_shotManager14157f960;
        int count = shots->CountActiveByOwner(type, id, this);
        int first[3] = {201, 101, 1};
        int last[3] = {212, 112, 12};
        for (int i = 0; i < count; ++i) {
            int entryId = shots->FindActor(type, id, this, i)->vf32();
            if (entryId >= first[size] && entryId <= last[size]) {
                return 0;
            }
        }
    }
    if ((flags & 0x2000000) != 0 && Func0CFFE0() != 0) {
        return 0;
    }

    // Room above the fighter, and between the ground and the ceiling.
    if ((flags & 0x4000000) != 0) {
        float ceiling = m_owned4e0 != nullptr ? m_owned4e0->m_ceilingHeightb4 : 0.0f;
        if (ceiling - m_pos1a70.y < 11.5f) {
            return 0;
        }
    }
    if ((flags & 0x8000000) != 0) {
        float ceiling = m_owned4e0 != nullptr ? m_owned4e0->m_ceilingHeightb4 : 0.0f;
        float ground = m_owned4e0 != nullptr ? m_owned4e0->m_groundHeightb0 : 0.0f;
        if (ceiling - ground < 11.5f) {
            return 0;
        }
    }

    // Skills that work once only.
    if ((flags & 0x10000000) != 0) {
        MobUsedSkills* record = g_mob_battle_stats->Func177050(m_index44);
        int kind = 0;
        int own = -1;
        if (slot > -1) {
            switch (slot) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 7:
                kind = 0;
                break;
            case 4:
            case 5:
                kind = 1;
                break;
            case 6:
                kind = 2;
                break;
            case 8:
                kind = 5;
                break;
            }
            own = slot;
        } else {
            switch (entry->m_buttonMask08) {
            case 0x100:
                own = 0;
                break;
            case 0x200:
                own = 1;
                break;
            case 0x400:
                own = 2;
                break;
            case 0x800:
                own = 3;
                break;
            case 0x1000:
                own = 4;
                kind = 1;
                break;
            case 0x2000:
                own = 5;
                kind = 1;
                break;
            case 0x4000:
                own = 8;
                kind = 5;
                break;
            case 0x8000:
                own = 6;
                kind = 2;
                break;
            }
        }
        std::unordered_set<int> used;
        record->Func1771B0(kind, &used);
        if (own > -1 && used.find(static_cast<short>(m_stats0b0.GetSkills()[own].m_data00->m_id0a)) != used.end()) {
            return 0;
        }
    }
    if ((flags & 0x20000000) != 0) {
        Mob* target = GetAimed();
        if (target == nullptr || target->m_stats0b0.m_value50 / target->m_stats0b0.m_factor054 > 0.25f) {
            return 0;
        }
    }
    if ((flags & 0x80000000) != 0) {
        Mob* target = GetAimed();
        if (target == nullptr || (target->m_flags68 & 0x20) == 0) {
            return 0;
        }
    }
    if ((more & 1) != 0) {
        int own = FindCommandSlot(file);
        int id = 0;
        int kind = 0;
        if (own != -1) {
            const MobStatsB0::SkillData* data = m_stats0b0.GetSkills()[own].m_data00;
            if (data != nullptr) {
                kind = data->GetKind();
                id = static_cast<short>(data->m_id0a);
            }
        }
        if (entry->m_level13 > MobGetSkillLevel(this, id, kind)) {
            return 0;
        }
    }
    if (entry->m_targetChara12 != 0) {
        Mob* target = GetAimed();
        if (target != nullptr && target->m_obj3f0 != nullptr &&
            entry->m_targetChara12 != reinterpret_cast<const unsigned char*>(target->m_obj3f0)[0x1b]) {
            return 0;
        }
    }
    if (entry->m_exclusion53 != 0 && MobIsExcluded(g_mob_exclusions, entry->m_exclusion53, -1) != 0) {
        return 0;
    }
    if (entry->m_receiverType4c == 6 && g_mob_ult_blocker->IsBlocked() != 0) {
        return 0;
    }
    if (entry->m_receiverType4c == 12 && m_sub_b10.Func1088F0() == 0) {
        return 0;
    }
    MobBattleSys* battle = g_mob_battle_sys;
    if (battle != nullptr && battle->GetLocalPlayers()->Func0928D0() != 0 && battle->m_subd5e0.Func1A2660(m_sub1fd0.m_kind31c) != 0) {
        int own = slot != -1 ? slot : FindCommandSlot(file);
        if (battle->m_subd5e0.Func1A24B0(m_index44, own) == 0) {
            return 0;
        }
    }
    return 1;
}

// The action a hit belongs to (GUESS: names).
struct MobHitAction {
    unsigned char m_pad00[0x20];
    short m_bacId20;
    unsigned char m_pad22[0x2a];
    int m_kind4c;
};
struct MobQuestHitCast {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28(); virtual void vf29();
    virtual void vf30(int arg1, float value);
    virtual void vf31(); virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39(); virtual void vf40();
    virtual void vf41(); virtual void vf42(); virtual void vf43(); virtual void vf44(); virtual void vf45();
    virtual void vf46(); virtual void vf47(); virtual void vf48(); virtual void vf49(); virtual void vf50();
    virtual void vf51(); virtual void vf52(); virtual void vf53(); virtual void vf54(); virtual void vf55();
    virtual void vf56(); virtual void vf57(); virtual void vf58(); virtual void vf59(); virtual void vf60();
    virtual void vf61(); virtual void vf62(); virtual void vf63(); virtual void vf64(); virtual void vf65();
    virtual void vf66(); virtual void vf67(); virtual void vf68(); virtual void vf69(); virtual void vf70();
    virtual void vf71(); virtual void vf72(); virtual void vf73(); virtual void vf74(); virtual void vf75();
    virtual void vf76(); virtual void vf77(); virtual void vf78(); virtual void vf79(); virtual void vf80();
    virtual void vf81(); virtual void vf82(); virtual void vf83(); virtual void vf84(); virtual void vf85();
    virtual void vf86(); virtual void vf87(); virtual void vf88(); virtual void vf89(); virtual void vf90();
    virtual void vf91(); virtual void vf92(); virtual void vf93(); virtual void vf94(); virtual void vf95();
    virtual void vf96(); virtual void vf97(); virtual void vf98(); virtual void vf99(); virtual void vf100();
    virtual void vf101(); virtual void vf102(); virtual void vf103(); virtual void vf104(); virtual void vf105();
    virtual void vf106(); virtual void vf107();
    virtual int vf108(int attackerEvent, int skillKind, int skill);  // GUESS: names
    unsigned char m_pad008[0x368];
    float m_value370;
};
// Sphere for the frustum test.
struct MobBounding {
    explicit MobBounding(float radius) : m_zero10(0), m_zero18(0), m_square1c(radius * radius), m_zero20(0), m_zero28(0), m_diameter2c(radius + radius) {}
    Eva::EmVector m_center00;
    unsigned __int64 m_zero10;
    int m_zero18;
    float m_square1c;
    unsigned __int64 m_zero20;
    int m_zero28;
    float m_diameter2c;
};
// What a giant sees, behind the members of Mob (GUESS: names).
struct MobGiantView {
    unsigned char m_frustum00[0x2c];  // Mob +0x673c
    int m_finished2c;                 // Mob +0x6768
};
inline float MobLength(const Eva::EmVector& v) {
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(MobLengthSquared(v))));
}
inline Eva::EmVector MobTransform(const Eva::EmMatrix& m, const Eva::EmVector& v) {
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(m.r[0], _mm_shuffle_ps(v.v, v.v, 0x00)), _mm_mul_ps(m.r[1], _mm_shuffle_ps(v.v, v.v, 0x55))),
                                  _mm_mul_ps(m.r[2], _mm_shuffle_ps(v.v, v.v, 0xaa))),
                       _mm_mul_ps(m.r[3], _mm_shuffle_ps(v.v, v.v, 0xff)));
    return out;
}
// Reactions that throw the fighter or hold it for long (GUESS: name).
__forceinline int MobIsLongReaction(unsigned short code) {
    switch (code) {
    case 0xe:
    case 0xf:
    case 0x10:
    case 0x11:
    case 0x14:
    case 0x15:
    case 0x1f:
        return 1;
    }
    return 0;
}

// The first command that follows the one in use.
inline const BcmEntry* MobGetNextEntry(const Command* command) {
    if (command == nullptr || command->m_curBcmNodeDA8 == nullptr || command->m_curBcmFileDA0 == nullptr) {
        return nullptr;
    }
    unsigned int offset = command->m_curBcmNodeDA8->m_childOffset34;
    return offset != 0 ? reinterpret_cast<const BcmEntry*>(reinterpret_cast<const unsigned char*>(command->m_curBcmFileDA0) + offset) : nullptr;
}
struct MobHitHead {
    float m_values[12];
};

// The fighter does something that no hit ends (GUESS: name).
__forceinline int Mob::IsUnshaken() {
    switch (vf77(-1)) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 0x18:
        break;
    case 0:
    case 6:
    case 7:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 25:
        return 1;
    }
    return (m_flags58 & 0x2000000) != 0 || (m_flags5c & 0x1109) != 0 || (m_flags60 & 0x214) != 0 ? 1 : 0;
}
__forceinline unsigned int Mob::GetAbsorbFlags(const MobHitEntry* entry, const MobHitRecord* record) {
    unsigned int flags = 2;
    if ((entry->m_flags53 & 1) != 0 && (m_stats0b0.m_flags00 & 1) != 0) {
        flags |= 0x1000;
    }
    if (record != nullptr && record->m_other48 != nullptr &&
        (record->m_other48->vf77(-1) == 0x11 || record->m_other48->vf77(-1) == 0x12 || record->m_other48->vf77(-1) == 0x13)) {
        flags |= 0x200;
    }
    return flags;
}
// Stamina that the hit takes from a fighter that loses it with every hit.
__forceinline float Mob::GetHitStamina(const MobHitRecord* record, int where, int isShot, int code) {
    float base = vf31(where);
    float cost = MobCalcDamage(record->m_attack84, static_cast<float>(LastHit().m_damage04 + record->m_damage88), base);
    float rate = 1.0f;
    if (m_link1e20[0] != nullptr) {
        rate = m_link1e20[0]->m_stats0b0.Func117F40() * m_stats0b0.Func117EF0();
        if ((m_flags5c & 2) != 0 && isShot != 0) {
            rate = 0.0f;
        }
    }
    if (vf77(where) == 8 && code != 0x18) {
        rate = 0.0f;
    }
    return cost * rate;
}

// 0x1400cb680: picks the hit of the frame that counts, takes its damage and tells what it does to the fighter.
MobHitReaction Mob::vf70(MobHitList* list, MobHitReport* report) {
    MobHitReaction reaction = {0, 0, 0.0f, 0.0f, 0.0f, -1, 0, nullptr};
    m_link1e20[2] = nullptr;
    if (report == nullptr) {
        return reaction;
    }
    __int64 count = list->m_count18068;
    if (count <= 0) {
        return reaction;
    }
    int layer;
    if (m_sub11d0.m_state3f0 == 0x30) {
        layer = Hit::GetShotDefendLayer(this);
    } else if (m_sub11d0.m_state3f0 == 0x51) {
        layer = Hit::GetAuxLayer34_35(this);
    } else {
        layer = Hit::GetShotAttackLayer(this);
    }

    // The hit that counts so far.
    int best = -1;
    int bestCode = -1;
    int bestKind = -1;
    int bestWhere = -1;
    int bestBlocked = 0;
    const MobHitEntry* bestEntry = nullptr;
    MobHitRecord* bestRecord = nullptr;
    float damage = 0.0f;
    float rawDamage = 0.0f;
    float recover = 0.0f;
    float ki = 0.0f;
    int clearRecoverable = 1;

    int isMelee = 0;
    int isShot = 0;
    int heals = 0;
    int takesShare = 0;
    int takesKi = 0;
    int isHeld = 0;  // the entries for a held fighter were used (GUESS: name)
    int counter19 = 0;
    int counter1a = 0;
    int counter1b = 0;
    int counter1c = 0;
    int counter1d = 0;
    int counter1e = 0;
    int guarded = 0;
    int answers20 = 0;
    int reflects = 0;
    int answers22 = 0;
    int reflectsOnce = 0;
    int keepsTime = 0;
    int freed = 0;
    int stays = 0;
    __int64 armor = Func11F880(0);
    __int64 armorBack = Func11F880(1);
    int hasPair = list->HasPair();

    for (__int64 i = 0; i < count; ++i) {
        MobHitRecord* record = &list->m_records[i];
        if (record->m_other48 != nullptr && record->m_other48->IsRemoteKind()) {
            m_flags70 |= 0x20000;
        } else {
            m_flags70 &= ~0x20000u;
        }
        if ((record->m_flags90 & 0x10000) == 0 && IsInvincible()) {
            continue;
        }
        if (hasPair != 0 && record->m_id34 == 0x21 && record->m_attackerLayer38 == 0x28 && record->m_shot60 != nullptr &&
            record->m_shot60->m_level32 < 0x384) {
            continue;
        }
        if (record->m_mob40 != this || record->m_id34 != layer || record->m_table70 == nullptr) {
            continue;
        }
        if (MobFunc10BB20(this, record) != 0) {
            continue;
        }
        if (m_value1f14 == 0x87a && record->m_other48 != nullptr) {
            int slot = record->m_skillSlot80;
            if (static_cast<unsigned int>(slot) <= 8) {
                const MobStatsB0::SkillData* data = record->m_other48->m_stats0b0.GetSkills()[slot].m_data00;
                if (data != nullptr && data->m_id08 == 0x87a && record->m_other48->m_sub11d0.m_bacId0b8 == 0x5df && m_value1f18 == 0x5df) {
                    continue;
                }
            }
        }

        // Two fighters that hit each other at the same time clash.
        Mob* target = record->m_mob40;
        Mob* other = record->m_other48;
        if (target != nullptr && other != nullptr) {
            if (record->m_skillSlot80 == -1 && (target->m_mode40 == 0 || target->m_mode40 == 3) && (other->m_mode40 == 0 || other->m_mode40 == 3) &&
                target->m_sub11d0.m_state3f0 != 0x41 && other->m_sub11d0.m_state3f0 != 0x41 && record->m_id34 == 0x20 &&
                record->m_attackerLayer38 == 0x22) {
                m_clash2710 = 1;
                m_clashIndex2714 = record->m_other48->m_index44;
                return reaction;
            }
            if (target->m_sub11d0.m_state3f0 == 0x41 && other->m_sub11d0.m_state3f0 == 0x41) {
                continue;
            }
        }

        // The entry of the hit goes by how the fighter takes it.
        int flag = record->m_table70->GetFlag();
        int isKind1 = MobIsKind1(record->m_kindd8);
        int kind = vf74(record->m_pos10, 0, flag, isKind1);
        if (armorBack != 0 && ((m_flags58 & 0x10) != 0 || kind != 3 || isKind1 != 0)) {
            kind = 5;
        }
        int front = vf74(record->m_pos10, 1, flag, isKind1);
        if (armor != 0 && ((m_flags58 & 0x10) != 0 || isKind1 != 0 || front != 3)) {
            front = 5;
        }
        guarded = front == 5;
        float scale = 1.0f;
        const MobHitEntry* entries = record->m_table70->m_entries;
        const MobHitEntry* entry = &entries[kind];
        MobBattleObj4AB8* rules = MobGetBattleObj4AB8();
        if (rules != nullptr) {
            if (entry->m_code00 != 10) {
                int isOwn = GetControlKind() <= 1;
                MobBattleObj4AB8* rules2 = MobGetBattleObj4AB8();
                if (rules2 != nullptr) {
                    m_value1f44 = IsUnshaken();
                    rules2->Func65C70(this, record, kind, isOwn, m_value1f44);
                }
            }
            if (rules->Func66860(this, record, kind) != 0) {
                continue;
            }
            scale = rules->Func646F0(record->m_mob40, record->m_other48);
        }

        // Damage.
        int part = record->m_part30;
        float raw = static_cast<float>(kind == 5 ? record->m_guardDamage8a : record->m_damage88) + static_cast<float>(entry->m_damage04);
        float hitDamage = MobCalcDamage(record->m_attack84, raw, vf30(part)) * scale;
        int isEcho = record->m_kindd8 == 1;
        float attack = 1.0f;
        if (Hit::GetHitLayerCategory(record->m_attackerLayer38) == 0) {
            int slot = record->m_skillSlot80;
            if (slot == -1) {
                attack = m_stats0b0.Func117E00(m_index44, isEcho);
            } else {
                attack = m_stats0b0.Func118080(m_index44, slot, isEcho);
            }
        }
        if (Hit::GetHitLayerCategory(record->m_attackerLayer38) == 1) {
            int slot = record->m_skillSlot80;
            if (slot == -1 || slot == 7) {
                attack = m_stats0b0.Func117F90(m_index44, isEcho);
            } else {
                attack = m_stats0b0.Func118220(m_index44, slot, isEcho);
            }
        }
        hitDamage *= attack;
        hitDamage *= m_sub2328.m_scale20;
        if (m_mode40 == 1) {
            hitDamage *= MobFunc13A960(this, part);
        } else if (m_mode40 == 2) {
            if (Func0BC3B0() != 0) {
                hitDamage *= Func0BBE80(part);
            } else {
                hitDamage = 0.0f;
            }
        } else if (m_mode40 == 3) {
            hitDamage *= Func0BAAC0(part);
        }
        if (m_sub11d0.m_state3f0 == 0x30) {
            hitDamage = 0.0f;
        } else if (m_sub11d0.m_state3f0 == 0x51) {
            if (g_mob_battle_sys != nullptr && record->m_mob40 != nullptr && record->m_other48 != nullptr &&
                g_mob_battle_sys->Func156480(record->m_mob40->m_index44, record->m_other48->m_index44) != 0) {
                hitDamage = 0.0f;
            }
            reaction.m_flags04 |= 0x400;
        }

        // Some hits have other entries for the last one, for a stamina break and for a fighter that is held.
        const MobHitTable* table = nullptr;
        if (entry->m_lastHitTable4c >= 0) {
            if ((m_flags78 & 4) == 0 && !(m_stats0b0.m_value50 - hitDamage > 0.0f) && record->m_file68 != nullptr) {
                table = MobFindHitTable(record->m_file68, entry->m_lastHitTable4c);
            }
        } else if (entry->m_breakTable70 >= 0 && Func0CFFE0() != 0 && record->m_file68 != nullptr) {
            table = MobFindHitTable(record->m_file68, entry->m_breakTable70);
        }
        if (table != nullptr) {
            entries = table->m_entries;
            entry = &entries[kind];
        }
        if (m_sub11d0.m_state3f0 == 0x2b) {
            if (record->m_skillSlot80 == -1 || MobIsLongReaction(entry->m_code00)) {
                table = m_files4f0[0] != nullptr ? MobFindHitTable(m_files4f0[0], 0x64) : nullptr;
                if (table != nullptr) {
                    entries = table->m_entries;
                    entry = &entries[kind];
                    isHeld = 1;
                }
            }
        } else if (m_sub11d0.m_state3f0 == 0x29) {
            if (MobIsLongReaction(entry->m_code00)) {
                table = m_files4f0[0] != nullptr ? MobFindHitTable(m_files4f0[0], 0x64) : nullptr;
                if (table != nullptr) {
                    entries = table->m_entries;
                    entry = &entries[kind];
                }
            }
        } else if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2c) <= 1) {
            if ((record->m_other48 == nullptr || record->m_other48->m_index44 != m_value6690) &&
                (record->m_skillSlot80 == -1 || MobIsLongReaction(entry->m_code00))) {
                table = m_files4f0[0] != nullptr ? MobFindHitTable(m_files4f0[0], 0x64) : nullptr;
                if (table != nullptr) {
                    entries = table->m_entries;
                    entry = &entries[kind];
                    isHeld = 1;
                }
            }
        }
        int code = entry->m_code00;
        int entryCode = code;
        short value0c = entry->m_value0c;
        short value0e = entry->m_value0e;
        if (code == 10) {
            if ((m_flags58 & 0x2000000) == 0 && (m_flags5c & 0x100) == 0 && !IsLowHealthFlag10() && !IsLowHealthFlag200() &&
                (m_flags5c & 0x1000) == 0 && vf77(-1) != 6 && vf77(-1) != 7) {
                continue;
            }
        }
        if ((record->m_flags90 & 1) != 0 && (m_flags54 & 0xc00) != 0) {
            continue;
        }
        if ((m_flags54 & 0x30) == 0 && vf62() != 0 && code <= 3) {
            continue;
        }
        if ((record->m_flags90 & 0x10000) == 0 && m_time1ea0 > 0.0f) {
            if (m_code1e9c == code) {
                continue;
            }
            m_code1e9c = -1;
            m_time1ea0 = 0.0f;
        }
        float hitRecover = entry->m_recover08;
        float rate = 1.0f;
        if (record->m_other48 != nullptr) {
            rate = record->m_other48->m_stats0b0.Func117F40() * m_stats0b0.Func117EF0();
        }
        float hitKi = static_cast<float>(entry->m_ki06 + record->m_ki8c) * rate;
        if (entry->m_invincible50 == 0) {
            hitKi *= XG::Game::Common::GetFrameRateRatio();
        }
        if (record->m_other48 != nullptr && record->m_ki8c == 0) {
            Hit::GetHitLayerCategory(record->m_attackerLayer38);
        }
        if (record->m_valuebc != 0) {
            report->m_flags14 |= 0x200;
        }
        m_flags60 &= ~8u;
        if (vf77(-1) == 6 || vf77(-1) == 7) {
            const BcmEntry* next = MobGetNextEntry(GetCommand());
            if (next != nullptr && Hit::GetHitLayerCategory(record->m_attackerLayer38) == 1 && (next->m_cancelFlags18 & 0x10000) != 0 &&
                (m_flags60 & 4) != 0) {
                m_flags60 |= 8;
            }
        }
        int blocked = 0;
        int takesOver = 0;
        if ((record->m_flags90 & 0x10000) == 0) {
            blocked = Func0DF7B0(const_cast<MobHitEntry*>(entry), list, record, kind, reinterpret_cast<int*>(&hitDamage), &hitRecover, &code,
                                 &clearRecoverable, &takesOver);
        }
        int where = vf82(part, record->m_pos10);
        if ((record->m_flags90 & 0x10000) == 0 && vf77(where) == 0) {
            continue;
        }
        if ((record->m_flags90 & 0x20000) != 0 && blocked != 0) {
            hitDamage = 0.0f;
        }
        if (vf77(-1) == 0xe || vf77(-1) == 0x14 || vf77(-1) == 0x15 || vf77(-1) == 0x19) {
            if (code != 0x18 && code != 0x1c && static_cast<int>(entry->m_flags64) >= 0 &&
                (record->m_attackerLayer38 == 0x26 || record->m_attackerLayer38 == 0x28)) {
                continue;
            }
        }
        if (static_cast<unsigned int>(m_sub11d0.m_state3f0 - 0x2c) <= 1 && record->m_other48 != nullptr &&
            record->m_other48->m_index44 == m_value6690 && (entry->m_flags64 & 0x4080000) == 0) {
            if (static_cast<unsigned int>(code - 0xe) <= 3 || code == 0x1f) {
                freed = 1;
            }
            code = 0;
            reaction.m_flags04 |= 0x800;
        }

        if (best == 0x1d || best < code || (best == 0 && blocked != 0 && takesOver != 0)) {
            reinterpret_cast<MobHitHead&>(m_vec1d60) = *reinterpret_cast<const MobHitHead*>(record);
            best = code;
            bestEntry = entry;
            bestRecord = record;
            bestKind = kind;
            bestCode = entryCode;
            Func0E6AA0(const_cast<MobHitEntry*>(entry), record->m_data78);
            LastHit().m_code00 = static_cast<unsigned short>(best);
            if (record->m_kindd8 != 1) {
                m_link1e20[0] = record->m_other48;
                m_link1e20[2] = record->m_other48;
            }
            m_value2720 = record->m_skillSlot80 == -1 && record->m_attackerLayer38 != 0x26 && record->m_attackerLayer38 != 0x28;
            other = record->m_other48;
            int slot = record->m_skillSlot80;
            if (other != nullptr && static_cast<unsigned int>(slot) <= 8 && other->m_stats0b0.GetSkills()[slot].m_data00 != nullptr) {
                static const int kinds[9] = {0, 0, 0, 0, 1, 1, 2, 4, 5};
                m_value1f10 = kinds[slot];
                m_value1f14 = static_cast<short>(other->m_stats0b0.GetSkills()[slot].m_data00->m_id08);
                m_value1f18 = other->m_sub11d0.m_bacId0b8;
                if (xv2p_ProtectIsGbbMode() != 0) {
                    MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
                    if (cast != nullptr) {
                        cast->Set414(m_value1f10, m_value1f14);
                    }
                }
            } else {
                if (xv2p_ProtectIsGbbMode() != 0) {
                    MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
                    if (cast != nullptr) {
                        cast->m_value41c = -1;
                        cast->m_value420 = -1;
                    }
                }
                m_value1f10 = -1;
                m_value1f14 = -1;
                m_value1f18 = -1;
            }
            int otherEvent = record->m_other48 != nullptr ? record->m_other48->m_sub1fd0.m_event_id330 : -1;
            int skillKind = m_value1f10;
            int skillId = m_value1f14;
            MobQuestHitCast* cast = reinterpret_cast<MobQuestHitCast*>(QmlIdToEventCast(m_sub1fd0.m_event_id330));
            if (cast != nullptr && cast->vf108(otherEvent, skillKind, skillId) != 0) {
                cast->vf30(0, cast->m_value370);
            }
            Mob* source = m_link1e20[0];
            if (source != nullptr && (source->m_flags54 & 0x400) != 0) {
                source = source->m_link1e20[1];
            }
            m_link1e20[1] = source;
            if (best > 0) {
                const MobHitEntry& last = LastHit();
                Timer1e38(0) = static_cast<float>(last.m_time4e);
                Timer1e38(1) = static_cast<float>(last.m_stop34);
                Timer1e38(4) = static_cast<float>(last.m_time72);
                Timer1e38(2) = static_cast<float>(last.m_time36);
                Timer1e38(3) = static_cast<float>(last.m_time38);
            }
            damage = hitDamage;
            rawDamage = raw;
            recover = hitRecover;
            ki = hitKi;
            if (best == 1) {
                clearRecoverable = 0;
            }
            bestBlocked = blocked;
            bestWhere = where;
            if (Hit::GetHitLayerCategory(record->m_attackerLayer38) == 0) {
                isMelee = 1;
            }
            if (Hit::GetHitLayerCategory(record->m_attackerLayer38) == 1) {
                isShot = 1;
            }

            // States that answer a hit: 0x19 to 0x1e, and the reflecting ones 0x20 to 0x22.
            if ((m_flags58 & 0x2000000) != 0 && vf77(-1) != 8 && MobStateFunc120650(m_sub11d0.m_state3f0) == 0) {
                if (isShot != 0) {
                    if (record->m_shot60 != nullptr && record->m_shot60->m_level32 <= 0x5f) {
                        counter19 = 1;
                    }
                } else if (m_value2720 != 0) {
                    counter19 = 1;
                } else if (best == 10) {
                    counter19 = 1;
                }
            }
            if ((m_flags5c & 8) != 0 && vf77(-1) != 8 && MobStateFunc120650(m_sub11d0.m_state3f0) == 0) {
                int state = m_sub11d0.m_state3f0;
                if (static_cast<unsigned int>(state - 0x2b) > 2 && (m_flags68 & 0xe) == 0 && state != 1 && state != 0xd && state != 0x1a &&
                    isShot == 0) {
                    if (m_value2720 != 0) {
                        counter1a = 1;
                    } else if (isMelee != 0) {
                        counter1a = 1;
                    } else if (best == 10) {
                        counter1a = 1;
                    }
                }
            }
            int has1b = (m_flags5c >> 8) & 1;
            int has1c = IsLowHealthFlag10();
            int has1d = IsLowHealthFlag200();
            if ((has1b != 0 || has1c != 0 || has1d != 0) && best != 1 && vf77(-1) != 8 && Func0C3AE0() != 0 && record->m_valued0 == -1) {
                int answered = 0;
                if (isShot != 0 ? (record->m_shot60 != nullptr && record->m_shot60->m_level32 <= 0x5f) : isMelee != 0) {
                    answered = static_cast<unsigned int>(record->m_skillSlot80) > 6 && record->m_skillSlot80 != 8;
                } else if (isShot == 0 && best == 10) {
                    answered = 1;
                }
                if (answered != 0) {
                    if (has1b != 0) {
                        counter1b = 1;
                    }
                    if (has1c != 0) {
                        counter1c = 1;
                    }
                    if (has1d != 0) {
                        counter1d = 1;
                    }
                }
            }
            if ((m_flags5c & 0x1000000) != 0 && isShot != 0 && record->m_shot60 != nullptr &&
                record->m_shot60->m_level32 <= m_sub6430.m_counter20c.m_level00) {
                if (m_sub6430.m_counter20c.Answers(record->m_skillSlot80)) {
                    answers20 = 1;
                }
                if (answers20 != 0 && best == 0) {
                    best = 0x20;
                    LastHit().m_code00 = 0x20;
                }
            }
            if ((m_flags60 & 4) != 0 && isShot != 0 && record->m_shot60 != nullptr) {
                if (record->m_shot60->m_level32 <= m_sub6430.m_value224) {
                    if (m_sub6430.Reflects(record->m_skillSlot80)) {
                        reflects = 1;
                    }
                    if (reflects != 0 && best == 0) {
                        best = 0x21;
                        LastHit().m_code00 = 0x21;
                        if (m_sub6430.m_value234 != 0) {
                            reflectsOnce = 1;
                            keepsTime = 1;
                            report->m_flags14 |= 0x800;
                        }
                    }
                }
                if (reflects == 0) {
                    StopReflect(0);
                }
            }
            if ((m_flags60 & 0x100) != 0 && isShot != 0 && record->m_shot60 != nullptr &&
                record->m_shot60->m_level32 <= m_sub6430.m_counter238.m_level00) {
                if (m_sub6430.m_counter238.Answers(record->m_skillSlot80)) {
                    answers22 = 1;
                }
                if (answers22 != 0 && best == 0) {
                    best = 0x22;
                    LastHit().m_code00 = 0x22;
                    std::memcpy(&LastHit().m_value10, &entries[5].m_value10, 0x18);
                }
            }
            if ((m_flags5c & 0x1000) != 0 && static_cast<unsigned int>(best - 1) > 1) {
                counter1e = 1;
            }
            if ((record->m_flags90 & 0x200) != 0 || (entry->m_flags64 & 0x10000) != 0) {
                heals = 1;
            }
            if ((entry->m_flags64 & 0x20000) != 0) {
                takesShare = 1;
            }
            if ((record->m_flags90 & 0x400) != 0) {
                takesKi = 1;
            }
            LastHit().m_value0e = value0e;
            LastHit().m_value0c = value0c;

            // What the attacker gets to know.
            if (record->m_other48 != nullptr && (record->m_other48->GetControlKind() <= 1 || record->m_other48->IsLocalPlayer()) &&
                record->m_kindd8 != 1) {
                report->m_attacker00 = record->m_other48;
                report->m_target08 = this;
                report->m_damage18 = best;
                report->m_stop1c = static_cast<float>(entry->m_stop30);
                report->m_stop20 = static_cast<float>(entry->m_stop74);
                report->m_stop24 = entry->m_stop78;
                report->m_ki28 = raw;
                report->m_value3c = record->m_skillSlot80;
                if (vf77(-1) == 7) {
                    report->m_stop1c = -1.0f;
                    report->m_stop20 = -1.0f;
                    report->m_stop24 = -1.0f;
                }
                const MobHitAction* action = static_cast<const MobHitAction*>(record->m_data78);
                report->SetFlag(0x20, action != nullptr && action->m_kind4c == 2);
                action = static_cast<const MobHitAction*>(record->m_data78);
                report->SetFlag(2, action != nullptr && (action->m_kind4c == 3 || action->m_kind4c == 4 || action->m_kind4c == 11));
                report->SetFlag(4, blocked != 0 || ((m_sub11d0.m_state3f0 == 0x2c || m_sub11d0.m_state3f0 == 0x2d) && (entry->m_flags64 & 0x80000) == 0));
                report->SetFlag(0x100, blocked != 0 && (vf77(-1) == 0x11 || vf77(-1) == 0x12));
                report->SetFlag(0x10, (record->m_flags90 & 0x40) != 0);
                report->m_shake2c = entry->m_shake68;
                report->m_shakeFrames2e = entry->m_shakeFrames6a;
            }
        }
        int landed = report->m_damage18;
        if (landed == 2 || landed == 4 || landed == 7 || landed == 9 || landed == 0x18 || landed == 0x19 || landed == 0x1a || landed == 0x1b) {
            if (g_mob_battle_sys != nullptr && g_mob_battle_sys->GetGoal() != nullptr) {
                m_sub6430.m_hasHitPos01c = 1;
                _mm_storeu_ps(m_sub6430.m_hitPos040.m, m_pos1a70.v);
            }
        }
        if (record->m_valuea8 >= 0) {
            report->m_flags14 |= 0x2000;
            report->m_value30 = record->m_valuea8;
            report->m_value34 = record->m_valueac;
            report->m_value38 = record->m_valueb8;
        }
    }

    reaction.m_record18 = bestRecord;
    if (m_mode40 == 1) {
        // Skills that end a giant whatever they do (GUESS).
        const char* name = MobGetSkillCode(g_mob_files->Func113D60(1), m_value1f14);
        if (name != nullptr) {
            for (unsigned int i = 0; i < 4; ++i) {
                if (std::strcmp(name, g_mob_finish_skills[i]) == 0) {
                    best = 0xc;
                    break;
                }
            }
        }
    }
    if (best == -1) {
        return reaction;
    }
    if (counter19 != 0) {
        if (GetControlKind() <= 1) {
            ChangeState(0x19);
        }
        report->m_flags14 |= 0x80;
        reaction.m_flags04 = 0x100;
        return reaction;
    } else if (counter1a != 0) {
        if (GetControlKind() <= 1) {
            ChangeState(0x1a);
        }
        report->m_flags14 |= 0x80;
        reaction.m_flags04 = 0x100;
        return reaction;
    } else if (counter1b != 0) {
        if (GetControlKind() <= 1) {
            ChangeState(0x1b);
        }
        report->m_flags14 |= 0x80;
        reaction.m_flags04 = 0x100;
        return reaction;
    } else if (counter1c != 0) {
        if (GetControlKind() <= 1) {
            ChangeState(0x1c);
        }
        report->m_flags14 |= 0x80;
        reaction.m_flags04 = 0x100;
        return reaction;
    } else if (counter1d != 0) {
        if (GetControlKind() <= 1) {
            ChangeState(0x1d);
        }
        report->m_flags14 |= 0x80;
        reaction.m_flags04 = 0x100;
        return reaction;
    } else if (counter1e != 0) {
        if (GetControlKind() <= 1) {
            ChangeState(0x1e);
        }
        report->m_flags14 |= 0x80;
        reaction.m_flags04 = 0x100;
        return reaction;
    }
    if (m_sub1fd0.m_kind31c == 0xe && ((m_flags58 & 0x100) != 0 || Func11F880(0) != 0)) {
        ChangeState(10);
        report->m_attacker00 = nullptr;
        MobHitReaction none = {0, 0, 0.0f, 0.0f, 0.0f, -1, 0, nullptr};
        return none;
    }
    if (answers20 != 0) {
        report->m_flags14 |= 4;
    } else if (reflects != 0) {
        report->m_flags14 |= 4;
        reaction.m_flags04 |= 0x400;
    }
    reaction.m_flags04 |= 1;
    if (isShot != 0) {
        reaction.m_flags04 |= 0x80;
    }
    if (reflectsOnce != 0) {
        reaction.m_flags04 |= 0x2000;
    }

    int unblockable = 0;
    int absorbed = 0;
    if (bestEntry != nullptr) {
        unblockable = bestEntry->m_flags64 & 0x40000000;
    }
    if (GetControlKind() <= 1) {
        if (unblockable == 0 && static_cast<unsigned int>(best - 1) <= 1) {
            if (m_sub1fd0.m_guardTime2f4 > 0.0f && m_sub1fd0.m_guardTime2f4 <= 12.0f &&
                (m_sub11d0.m_bacId0b8 == 0x36 || m_sub11d0.m_bacId0b8 == 0x39)) {
                absorbed = 1;
                reaction.m_flags04 |= GetAbsorbFlags(bestEntry, bestRecord);
            }
            if ((m_flags58 & 0x100) != 0 && Func11F880(0) != 0 && !((vf77(-1) == 5 || vf77(-1) == 0x15) && guarded != 1) &&
                m_sub11d0.m_state3f0 != 9 && m_sub11d0.m_state3f0 != 0x15 && vf77(-1) != 3 && vf77(-1) != 2 && vf77(-1) != 0x13 &&
                vf77(-1) != 0x14) {
                absorbed = 1;
                reaction.m_flags04 |= GetAbsorbFlags(bestEntry, bestRecord);
            }
            if (m_sub11d0.m_absorbs6a8 != 0 && (reaction.m_flags04 & 2) != 0) {
                MobHitReaction none = {0, 0, 0.0f, 0.0f, 0.0f, -1, 0, nullptr};
                return none;
            }
        }
        if (absorbed == 0) {
            int taken = 0;
            if (takesKi != 0) {
                if (best != 0 && best != 0x1d && damage >= 0.0f && !IsRemoteKind() && (m_flags58 & 0x20000) == 0) {
                    m_stats0b0.m_ki05c -= damage;
                    if (m_stats0b0.m_ki05c < 0.0f) {
                        m_stats0b0.m_ki05c = 0.0f;
                        if (m_state4e8 != nullptr) {
                            m_state4e8->vf33(m_sub11d0.m_value114, m_sub11d0.m_value118);
                        }
                    }
                }
                taken = 1;
            }
            if (heals != 0) {
                Heal(damage);
                taken = 1;
            }
            if (takesShare != 0) {
                damage = m_stats0b0.m_value50 - (1.0f - rawDamage * 0.01f) * m_stats0b0.m_factor054;
            }
            if (taken == 0) {
                Damage(damage, recover, clearRecoverable, 0, 0, 0);
            }
        }
    }
    if (absorbed == 0 && takesKi == 0 && heals == 0) {
        m_value6694 += damage;
        MobBattleObj4AB8* rules = MobGetBattleObj4AB8();
        if (rules != nullptr) {
            rules->Func65630(this, bestRecord != nullptr ? bestRecord->m_other48 : nullptr, damage);
        }
    }

    // How long both stand still.
    reaction.m_stop08 = static_cast<float>(LastHit().m_remoteTime32);
    reaction.m_stop0c = static_cast<float>(LastHit().m_stop76);
    reaction.m_stop10 = LastHit().m_stop7c;
    if (vf77(-1) == 7) {
        reaction.m_stop08 = -1.0f;
        reaction.m_stop0c = -1.0f;
        reaction.m_stop10 = -1.0f;
    }
    int status = vf77(-1);
    if (status == 0x11 || status == 0x12) {
        if (Func0CFFE0() == 0) {
            MobBattleObj4AB8* rules = MobGetBattleObj4AB8();
            if (rules != nullptr) {
                float frames = -1.0f;
                rules->Func64AD0(this, &frames);
                if (frames > 0.0f) {
                    reaction.m_stop08 = frames;
                }
            }
        }
        if ((LastHit().m_status54 & 1) != 0) {
            LastHit().m_status54 &= ~1u;
        }
    }
    if (status == 0x13 && (LastHit().m_status54 & 1) != 0) {
        LastHit().m_status54 &= ~1u;
    }
    if (IsRemoteKind() && bestEntry != nullptr) {
        Func0E2620(bestRecord, m_value1e18, &LastHit(), bestEntry->m_code00, bestWhere, bestBlocked, 0, freed, 0);
    }
    int state = Func0E1590(best, m_value1e18, &LastHit());
    if (state != 0) {
        g_mob_vfx_system->Func963CF0(&m_vfx9e0);
        g_shotManager14157f960->CancelByOwner(this);
    }
    if (keepsTime == 0 && bestEntry != nullptr && bestEntry->m_code00 != LastHit().m_code00) {
        const MobHitAction* action = nullptr;
        if (static_cast<unsigned int>(m_mode40 - 1) <= 1 && bestRecord != nullptr) {
            action = static_cast<const MobHitAction*>(bestRecord->m_data78);
        }
        if (action != nullptr && static_cast<unsigned int>(action->m_bacId20 - 0x208) <= 9) {
            if (LastHit().m_invincible50 >= 0) {
                float frames = 0.0f;
                if (IsRemoteKind() && LastHit().m_remoteTime32 > 0) {
                    frames = static_cast<float>(LastHit().m_remoteTime32);
                }
                m_invincibleTime1e98 = frames + 4.0f;
            }
        } else {
            SetInvincibleTime(10.0f);
        }
    } else if (best != -1 && best != 0 && best != 0x1d && best != 0x21) {
        SetInvincibleTime(10.0f);
    }
    if (report->m_attacker00 != nullptr) {
        if (bestKind == 5 || state == 0x15) {
            report->m_flags14 |= 1;
        } else if (isHeld != 0) {
            report->m_flags14 |= 0x40;
        }
    }
    if (GetControlKind() <= 1 && takesKi == 0) {
        float gain = m_stats0b0.m_factor074;
        if ((m_stats0b0.m_flags00 & 0x20) == 0 && (m_stats0b0.m_flags00 & 0x10) != 0) {
            gain *= m_stats0b0.m_kiGainScale3c;
        }
        if (m_sub1fd0.m_kind31c == 0xa) {
            gain = m_stats0b0.m_factor074;
        }
        gain *= rawDamage;
        float share;
        switch (vf77(-1)) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 0x13:
        case 0x15:
        case 0x16:
        case 0x17:
        case 0x18:
            share = 0.0f;
            break;
        case 1:
        case 2:
        case 0x14:
            share = 0.25f;
            break;
        default:
            share = state == 0x15 ? 0.125f : 0.25f;
            break;
        }
        AddKi(share * gain, 1);
    }
    reaction.m_shake14 = report->m_shake2c;
    reaction.m_shakeFrames16 = report->m_shakeFrames2e;
    if (best > 0) {
        if ((LastHit().m_flags64 & 0x100000) != 0) {
            reaction.m_flags04 |= 4;
        }
        if (bestRecord != nullptr && (bestRecord->m_flags90 & 1) != 0) {
            reaction.m_flags04 |= 8;
        }
    }
    if (bestBlocked != 0 && (LastHit().m_flags64 & 0x2000000) == 0) {
        reaction.m_flags04 |= 0x10;
        if (isMelee != 0) {
            reaction.m_flags04 |= 0x20;
        }
        if (isShot != 0) {
            reaction.m_flags04 |= 0x40;
        }
    }

    // The counts for the results.
    if (bestRecord != nullptr) {
        Mob* target = bestRecord->m_mob40;
        if (target != nullptr) {
            if (damage > 0.0f) {
                g_mob_battle_stats->Func177F10(target->m_index44);
            }
            if (state == 0x15) {
                g_mob_battle_stats->Func178810(target->m_index44);
            }
        }
        Mob* attacker = bestRecord->m_other48;
        if (attacker != nullptr) {
            if (state != 0 && state != 0x15) {
                if (attacker->m_value28c8 == 0 && g_mob_battle_stats->Func179DB0(attacker->m_index44) != 0) {
                    attacker->m_value28c8 = 1;
                }
                if (attacker->m_sub11d0.m_value6b0 != 0) {
                    g_mob_battle_stats->Func178BC0(attacker->m_index44);
                }
                if (bestKind == 3) {
                    g_mob_battle_stats->Func177530(attacker->m_index44);
                }
            }
            g_mob_battle_stats->Func178940(attacker->m_index44, damage);
        }
        target = bestRecord->m_mob40;
        attacker = bestRecord->m_other48;
        if (target != nullptr && attacker != nullptr) {
            if (isMelee != 0) {
                g_14157f958->Func7F9670(target->m_sub1fd0.m_event_id330, attacker->m_sub1fd0.m_event_id330, damage);
            }
            if (isShot != 0) {
                g_14157f958->Func7F9670(target->m_sub1fd0.m_event_id330, attacker->m_sub1fd0.m_event_id330, damage);
            }
        }
    }
    if (state != 0) {
        if (state != 0x15) {
            int source = m_link1e20[1] != nullptr ? m_link1e20[1]->m_index44 : -1;
            int slot = -1;
            short shotId = 0;
            int isEcho = 0;
            if (bestRecord != nullptr) {
                slot = bestRecord->m_skillSlot80;
                shotId = bestRecord->m_shotIdbe;
                isEcho = bestRecord->m_kindd8 == 1;
            }
            Mob* attacker = isEcho == 0 ? MobGetByIndex(source) : nullptr;
            if (attacker != nullptr) {
                int stat = MobBcmEntryStat(reinterpret_cast<const void*>(m_value1e18));
                if (slot >= 0) {
                    if (slot <= 3) {
                        stat = 4;
                    } else if (slot <= 5) {
                        stat = 5;
                    }
                }
                int self = m_index44;
                if (static_cast<unsigned int>(self) <= 13) {
                    if (slot == 7) {
                        attacker->m_values288c[self] = 0;
                    }
                    if (attacker->m_values288c[self] == 0 && g_mob_battle_stats->Func179810(source, self, stat, slot, shotId) != 0) {
                        if (slot == -1) {
                            g_mob_battle_stats->Func1773A0(source, -1);
                        } else if (attacker->m_values288c[self] == 0) {
                            g_mob_battle_stats->Func1773A0(source, slot);
                            attacker->m_values288c[self] = 1;
                        }
                    }
                }
            }
        }
        if (IsRemoteKind()) {
            float shown = ((m_stats0b0.m_flags00 & 0x10) != 0 ? m_stats0b0.m_damageScale44 : 1.0f) * damage;
            m_lastDamage1e4c = shown;
            if (m_comboCount1e8c >= 1) {
                m_comboDamage1e50 += shown;
                if (m_link1e20[0] != nullptr) {
                    m_comboDamageBy1e54[m_link1e20[0]->m_index44] += shown;
                }
            } else {
                m_comboDamage1e50 = shown;
            }
        }
        int uncounted = state == 0x15 || state == 0x2e;
        if (bestBlocked != 0 && (vf77(-1) == 5 || vf77(-1) == 0x15)) {
            uncounted = 1;
        }
        if (uncounted == 0) {
            m_flags54 |= 2;
            ++m_comboCount1e8c;
            if (bestRecord != nullptr) {
                m_comboMob1e90 = bestRecord->m_other48;
                if (bestRecord->m_kindd8 != 1 && bestRecord->m_other48 != nullptr) {
                    g_mob_battle_stats->Func177A90(bestRecord->m_other48->m_index44, m_comboCount1e8c);
                }
            }
        }
    }
    if (m_link1e20[0] != nullptr) {
        __int64 index = m_link1e20[0]->m_index44;
        g_mob_battle_stats->Func178DF0(static_cast<int>(index), m_comboDamageBy1e54[index]);
    }
    if (IsRemoteKind()) {
        return reaction;
    }

    // Stamina: giants and the like lose it with every hit, the others when they are hit out of something.
    if (m_mode40 == 1) {
        if (bestRecord != nullptr && takesKi == 0) {
            float cost = GetHitStamina(bestRecord, bestWhere, isShot, best);
            vf79(cost, m_link1e20[0], bestWhere, -1, -1);
            if (cost != 0.0f && m_sub11d0.m_state3f0 != 0x16 && vf32(bestWhere) != 0) {
                state = (m_flags54 & 0x30) != 0 ? 0x1f : 0x16;
            }
        }
    } else if (m_mode40 == 2) {
        if (bestRecord != nullptr && takesKi == 0) {
            float cost = GetHitStamina(bestRecord, bestWhere, isShot, best);
            vf79(cost, m_link1e20[0], bestWhere, -1, -1);
            if (cost != 0.0f && m_sub11d0.m_state3f0 != 0x16 && Func0BBE70() == 10 && Func0BC3B0() == 0 && vf32(bestWhere) != 0) {
                Func0BC420();
                Func0BC430();
                state = (m_flags54 & 0x30) != 0 ? 0x1f : 0x16;
            }
        }
    } else if (m_sub1fd0.m_kind31c == 0xc && bestRecord != nullptr && takesKi == 0) {
        float base = vf31(bestWhere);
        float cost = MobCalcDamage(bestRecord->m_attack84, static_cast<float>(LastHit().m_damage04 + bestRecord->m_damage88), base);
        float rate = 1.0f;
        if (m_link1e20[0] != nullptr) {
            rate = m_link1e20[0]->m_stats0b0.Func117F40() * m_stats0b0.Func117EF0();
        }
        vf79(rate * cost, m_link1e20[0], -1, -1, -1);
        if (vf32(-1) != 0) {
            state = 0x16;
        }
    }
    if (m_mode40 == 3) {
        if (bestRecord != nullptr && takesKi == 0) {
            float cost = GetHitStamina(bestRecord, bestWhere, isShot, best);
            int group = -1;
            if (Hit::GetHitLayerCategory(bestRecord->m_attackerLayer38) == 0) {
                group = bestRecord->m_skillSlot80 == -1 ? 0 : 2;
            }
            if (Hit::GetHitLayerCategory(bestRecord->m_attackerLayer38) == 1) {
                group = bestRecord->m_skillSlot80 == -1 || bestRecord->m_skillSlot80 == 7 ? 1 : 3;
            }
            vf79(cost, m_link1e20[0], bestWhere, Func0BAAF0(bestEntry), group);
            if (cost != 0.0f && m_sub11d0.m_state3f0 != 0x16) {
                int broken = vf32(bestWhere);
                int holds = Func0BAE60();
                if (broken != 0 && holds == 0) {
                    state = 0x16;
                }
            }
            if (Func0BA9E0() == 0 && (static_cast<unsigned int>(bestCode - 0xe) <= 3 || bestCode == 0x1f)) {
                stays = 1;
            }
            if ((LastHit().m_status54 & 0xf0001) != 0 || (LastHit().m_status54 & 0x100000) != 0) {
                stays = 1;
            }
        }
    } else if (absorbed == 0) {
        int costs = 0;
        if (state == 0x18) {
            costs = 1;
        } else if (bestBlocked != 0 && (vf77(-1) == 5 || vf77(-1) == 0x15)) {
            costs = 1;
        } else if (bestBlocked != 0 && (vf77(-1) == 2 || vf77(-1) == 0x14)) {
            int own = m_sub11d0.m_state3f0;
            costs = own == 9 || own == 0xb || own == 0xc || state == 0x15;
        } else if (bestBlocked != 0 && (vf77(-1) == 0x11 || vf77(-1) == 0x12)) {
            costs = 1;
        } else if ((m_flags5c & 0x1000) == 0 && state == 0x15) {
            costs = 1;
        }
        if (costs != 0) {
            if (m_link1e20[0] != nullptr) {
                const MobStatsB0& stats = m_link1e20[0]->m_stats0b0;
                ki *= (stats.m_flags00 & 0x10) != 0 ? stats.m_staminaScale40 : 1.0f;
            }
            if (bestBlocked != 0 && static_cast<unsigned int>(vf77(-1) - 0x11) <= 1) {
                int own = m_sub11d0.m_state3f0;
                if (own != 9 && own != 0xb && own != 0xc && takesKi == 0) {
                    MobBattleObj4AB8* rules = MobGetBattleObj4AB8();
                    if (rules != nullptr) {
                        float rate = 1.0f;
                        rules->Func64B80(this, &rate);
                        ki = rate * damage;
                    }
                }
            }
            vf79(ki, m_link1e20[0], -1, -1, -1);
            if (vf32(-1) != 0) {
                state = 0x16;
            }
        }
    }
    if (bestEntry != nullptr) {
        Func0E2620(bestRecord, m_value1e18, &LastHit(), bestEntry->m_code00, bestWhere, bestBlocked, state == 0x16, freed, stays);
    }

    // A giant that sees the fighter whose finishing skill hit it.
    if (m_mode40 == 1 && m_sub11d0.m_state3f0 != 0x16 && best == 0xc && bestRecord != nullptr && bestRecord->m_part30 != -1) {
        Mob* attacker = bestRecord->m_other48;
        Eva::EmVector center = Eva::EmMathConst::vW;
        attacker->m_body4d8->vf66(&center, 1);
        float radius = *reinterpret_cast<const float*>(reinterpret_cast<const unsigned char*>(attacker->m_files4d0->m_bcs00->m_header08) + 0x44) + 0.15f;
        MobBounding bounding(radius);
        bounding.m_center00 = center;
        Eva::EmMatrix head = Eva::EmMathConst::mIdentity;
        m_body4d8->vf72(head, 2);
        Eva::EmVector eye;
        eye.v = head.r[3];
        head.r[3] = Eva::EmMathConst::vW.v;
        Eva::EmVector ahead = MobTransform(head, Eva::EmVector(0.0f, 0.0f, -1.0f, 1.0f));
        MobNormalize(&ahead, MobLength(ahead));
        Eva::EmVector at = eye + ahead;
        Eva::EmMatrix view;
        MobMatrixLookAt(&view, &eye, &at, &Eva::EmMathConst::vUp);
        MobGiantView* sight = reinterpret_cast<MobGiantView*>(reinterpret_cast<unsigned char*>(this) + 0x673c);
        Eva::EmVector out;
        if (Eva::emCalcViewFrustumCulling(&out, &Eva::EmMathConst::mIdentity, &view, reinterpret_cast<const Eva::EmFrustum*>(sight->m_frustum00),
                                          reinterpret_cast<const Eva::EMG_BOUNDING*>(&bounding)) != 0) {
            state = 0x16;
            sight->m_finished2c = 1;
        }
    }
    if (m_value1f44 != 0 && state != 0) {
        MobBattleObj4AB8* rules = MobGetBattleObj4AB8();
        if (rules != nullptr && bestRecord != nullptr) {
            int flag = bestRecord->m_table70->GetFlag();
            int kind = vf74(bestRecord->m_pos10, 0, flag, MobIsKind1(bestRecord->m_kindd8));
            rules->Func65C70(this, bestRecord, kind, GetControlKind() <= 1, 0);
        }
    }
    reaction.m_state00 = state;
    return reaction;
}

// 0x1400d5430
void MobSub1BF0::Reset() {
    m_kind00 = 0;
    m_flags02 = 0;
    m_value04 = 0;
    m_lead08 = 0;
    m_bone0c = 0;
    m_targetBone10 = 0;
    m_offset20 = Eva::EmMathConst::vZero;
    m_start30 = Eva::EmMathConst::vW;
    m_end40 = Eva::EmMathConst::vW;
    m_time50 = 0.0f;
    m_value54 = -1;
    m_value58 = -1;
    m_warps5c = 0;
    m_dest60 = Eva::EmMathConst::vW;
    m_control70 = Eva::EmMathConst::vW;
    m_step80 = 0;
    m_velocity90 = Eva::EmMathConst::vW;
    m_dira0 = Eva::EmMathConst::vW;
    m_ceilingb0 = 0.0f;
}

// An offset to the side (x), up (y) and along (z) a way (GUESS: name).
__forceinline Eva::EmVector MobPathOffset(const Eva::EmVector& offset, const Eva::EmVector& way) {
    const Eva::EmVector& up = Eva::EmMathConst::vUp;
    Eva::EmVector side(up.y * way.z - up.z * way.y, up.z * way.x - up.x * way.z, up.x * way.y - up.y * way.x, up.w);
    Eva::EmVector sum = way * offset.z + side * offset.x;
    sum.y += offset.y;
    return sum;
}

// The object of a quest that a path can lead to (GUESS).
struct MobPathGoal {
    unsigned char m_pad00[0xd0];
    Eva::EmVector m_posd0;
};
extern const unsigned int g_mob_path_steps;  // dat_140f6dcf4, 100

__forceinline Eva::EmVector Mob::GetCenterInline() {
    Eva::EmVector pos = GetPosInline();
    pos.y += m_stats0b0.m_centerHeight24c;
    return pos;
}

__forceinline void Mob::ClearDash() {
    m_value1b90 = 0;
    m_vec1ba0 = Eva::EmMathConst::vW;
    m_vec1bb0 = Eva::EmMathConst::vW;
    m_value1bc0 = 0.0f;
    m_value1bc4 = 0;
    m_vec1bd0 = Eva::EmMathConst::vW;
    m_value1be0 = 0;
}

__forceinline int Mob::SweepStep(const Eva::EmVector* from, Eva::EmVector* to, int layers, float away) {
    Eva::EmVector normal = Eva::EmMathConst::vW;
    float share = 0.0f;
    if (MobBodyCastRay(m_owned4e0->GetBody(), from, to, layers, nullptr, &normal, &share) == 0) {
        return 0;
    }
    Eva::EmVector stop = *to;
    if (share > 0.0f) {
        stop = (*to - *from) * (share * 0.9f) + *from;
    }
    *to = stop + normal * away;
    return 1;
}

__forceinline void Mob::UpdateGrounded() {
    if (IsTouchingGround() != 0 && m_sub1fd0.m_kind31c != 0xb && (m_flags54 & 0x20) == 0 &&
        ((m_flags54 & 0x1000) == 0 || m_velocity1a90.y <= 0.0f)) {
        SetGrounded();
    } else {
        LeaveGround();
    }
}

__forceinline void Mob::SetDirInline(const Eva::EmVector* dir, int apply) {
    if (g_mob_battle_sys->Func155E40() != 0 || !IsReplayed()) {
        ApplyDir(dir, apply);
    }
}

__forceinline void Mob::SetPitchInline(float pitch) {
    m_motion1cb0[3] = QuantizeAngle(pitch);
    if (m_motion1cb0[3] <= 3.14159274f) {
        m_motion1cb0[3] = Smaller(m_motion1cb0[3], g_mob_pitch_max);
    } else {
        m_motion1cb0[3] = Larger(m_motion1cb0[3], g_mob_pitch_min);
    }
    m_motion1cb0[3] = MobNearestAngle(m_motion1cb0[2], m_motion1cb0[3]);
}

// 0x1400c2ee0: a request with a value; GUESS: names.
void Mob::SetRequest(int on, int value, float time) {
    m_sub1fd0.m_value230 = on != 0 ? 1 : 0;
    m_sub1fd0.m_id234 = -1;
    m_sub1fd0.m_value238 = value;
    m_sub1fd0.m_requestTime23c = time;
}

// 0x1400c2f10: the other kind of request; GUESS: names.
void Mob::SetAimRequest(int on, float time) {
    m_sub1fd0.m_value230 = on != 0 ? 2 : 0;
    m_sub1fd0.m_requestTime23c = time;
}

// 0x1400c4ba0: puts the fighter in state 0x35, unless it is out of the battle.
int Mob::StartState35(int id) {
    if ((m_flags54 & 0x2000) != 0) {
        return 0;
    }
    m_sub1fd0.m_id30c = MobFunc06D1B0(id);
    m_flags54 |= 0x4000000;
    ChangeState(0x35);
    return 1;
}

// 0x1400c6120: 1 when the fighter does one of the things that the mask names; GUESS: names.
int Mob::IsBusy(unsigned int mask, const MobBusyArg* arg) {
    if (mask == 0) {
        return 1;
    }
    int state = m_sub11d0.m_state3f0;
    if ((mask & 1) != 0) {
        if (state > 0 && (state <= 2 || state == 0xd || static_cast<unsigned int>(state - 0x1a) <= 4)) {
            return 1;
        }
        if (GetCommand()->vf37(2, 0) != 0) {
            return 1;
        }
        if (GetCommand()->vf37(0x100000, 0) != 0 && (arg->m_kind4c == 1 || arg->m_kind4c == 0xa)) {
            return 1;
        }
        if (state == 8) {
            switch (m_sub11d0.m_bacId0b8) {
            case 0xd: case 0xe: case 0xf: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14:
            case 0x2c4: case 0x2c7: case 0x2ca: case 0x2cd:
                return 1;
            }
        }
    }
    if ((mask & 2) != 0 && (state == 0x12 || static_cast<unsigned int>(state - 0x19) <= 5)) {
        return 1;
    }
    if ((mask & 4) != 0 && state == 8) {
        int action = m_sub11d0.m_bacId0b8;
        if (action == 8 || action == 0xb || action == 0x1c7) {
            return 1;
        }
    }
    if ((mask & 8) != 0 && (static_cast<unsigned int>(state - 9) <= 3 || state == 0x15)) {
        return 1;
    }
    if ((mask & 0x80) != 0 && state == 0x15) {
        return 1;
    }
    if ((mask & 0x10) != 0) {
        if (MobStateFunc120650(state) != 0) {
            if (state != 0x24 && static_cast<unsigned int>(state - 0x2b) > 2 && state != 0x34) {
                return 1;
            }
            if (state == 0x34 && ((m_value1f38 != 0 && m_value1f3c <= 0.0f) || m_value1f40 != 0)) {
                return 1;
            }
        }
        if (state == 0x2e) {
            switch (m_sub11d0.m_bacId0b8) {
            case 0xc0: case 0xc2: case 0xdb:
            case 0x2f3: case 0x2f4: case 0x2f5: case 0x2f6: case 0x2f7: case 0x2f8: case 0x2f9: case 0x2fa:
                return 1;
            }
        }
    } else {
        if (state == 4) {
            const MobAction& action = Action();
            if ((mask & 0x20) != 0 && (action.IsCurrentActionInTable(1) != 0 || action.IsCurrentActionInTable(2) != 0 ||
                                       action.IsCurrentActionInTable(3) != 0)) {
                return 1;
            }
            if ((mask & 0x40) != 0 && (action.IsCurrentActionInTable(6) != 0 || action.IsCurrentActionInTable(7) != 0 ||
                                       action.IsCurrentActionInTable(8) != 0 || action.IsCurrentActionInTable(0xb) != 0 ||
                                       action.IsCurrentActionInTable(0xc) != 0 || action.IsCurrentActionInTable(0xd) != 0)) {
                return 1;
            }
        } else if (state == 8) {
            unsigned int bit = 0;
            switch (m_sub11d0.m_bacId0b8) {
            case 0xe: case 0x2c4: bit = 0x100; break;
            case 0x10: case 0x2c7: bit = 0x200; break;
            case 0x12: case 0x2ca: bit = 0x400; break;
            case 0x14: case 0x2cd: bit = 0x800; break;
            }
            if ((mask & bit) != 0) {
                return 1;
            }
        }
    }
    if ((mask & 0x1000) != 0) {
        switch (m_sub11d0.m_bacId0b8) {
        case 0x302: case 0x303: case 0x304: case 0x305:
            return 1;
        }
    }
    if (MobFunc120520(this) != 0) {
        return 1;
    }
    return 0;
}

// 0x1400c6480: takes the level the fighter reached in this battle: shows the effect and works the values out again, health and ki stay; GUESS: names.
void Mob::ApplyLevel(int always) {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return;
    }
    MobBattleSubD5E0& levels = sys->m_subd5e0;
    if (levels.Func1A27C0(m_index44) != 1) {
        return;
    }
    int level = levels.Func1A1530(m_index44);
    if (always == 0 && m_stats0b0.m_value30c == level) {
        return;
    }
    if (m_stats0b0.m_value30c < level) {
        MobVfxParam param;
        param.m_effectId00 = 0x47;
        param.m_owner08 = &m_vfx9e0;
        g_mob_vfx_system->Play(&param, 0, 6, 0, -1, -1);
    }
    m_stats0b0.m_value30c = level;
    if (g_mob_resources == nullptr) {
        return;
    }
    float hp = m_stats0b0.m_hp0bc;
    float ki = m_stats0b0.m_ki05c;
    MobBattleObj4AB8* players = MobGetBattleObj4AB8();
    if (players != nullptr) {
        MobEventCast* cast = QmlIdToEventCast(players->Func64CE0(this));
        if (cast != nullptr) {
            cast->vf08(1, 0);
        }
    }
    m_stats0b0.m_value50 = m_stats0b0.m_factor054;
    m_stats0b0.m_ki05c = ki;
    if (ki > m_stats0b0.m_maxKi060) {
        m_stats0b0.m_ki05c = m_stats0b0.m_maxKi060;
    }
    m_stats0b0.m_hp0bc = hp;
    if (hp > m_stats0b0.m_factor0c0) {
        m_stats0b0.m_hp0bc = m_stats0b0.m_factor0c0;
    }
}

// 0x1400c66a0: GUESS: name.
int Mob::HasKi(float amount) {
    return amount >= 0.0f && amount <= m_stats0b0.m_ki05c ? 1 : 0;
}

// 0x1400c66c0: looks for a steep wall ahead that the way runs into; GUESS: names.
int Mob::FindWall(float distance, const Eva::EmVector* way, Eva::EmVector* normal) {
    if (MobFunc279600(this) != 0 && vf62() == 0) {
        return 0;
    }
    Eva::EmVector dir = *way;
    dir.y = 0.0f;
    float length = std::sqrt(dir.x * dir.x + dir.z * dir.z);
    if (length != 0.0f) {
        dir = dir * (1.0f / length);
    }
    Eva::EmVector from;
    m_body4d8->vf66(&from, 4);
    from.y += m_stats0b0.m_centerHeight24c * -0.5f;
    Eva::EmVector to = from + dir * distance;
    Eva::EmVector wall;
    MobRayHit hit;
    if (MobCastRay(&from, &to, 0x1f, nullptr, &wall, &hit) == 0) {
        return 0;
    }
    if (wall.x * wall.x + wall.y * wall.y + wall.z * wall.z == 0.0f) {
        return 0;
    }
    const Eva::EmVector& up = Eva::EmMathConst::vUp;
    float slope = wall.x * up.x + wall.y * up.y + wall.z * up.z;
    if (slope < 0.3f && slope > -0.3f && wall.x * dir.x + wall.y * dir.y + wall.z * dir.z < -0.5f) {
        if (normal != nullptr) {
            *normal = wall;
        }
        return 1;
    }
    return 0;
}

// 0x1400c69d0: GUESS: name.
void Mob::EmptyList6678() {
    m_list6678.ClearNodes();
}

// 0x1400c7f60: the id of the skill in a slot, -1 without one.
int Mob::Func0C7F60(int slot) {
    if (static_cast<unsigned int>(slot) <= 8) {
        const MobStatsB0::SkillData* skill = m_stats0b0.GetSkills()[slot].m_data00;
        if (skill != nullptr) {
            return static_cast<short>(skill->m_id0a);
        }
    }
    return g_mob_no_skill;
}

// 0x1400c7f90: tells the battle interface about this fighter.
void Mob::Func0C7F90(int arg1, int arg2) {
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return;
    }
    MobBattleObj4A70* obj = sys->GetObj4A70();
    if (obj != nullptr) {
        obj->Func1F3950(m_index44, arg1, arg2);
    }
}

// 0x1400d8950: makes the animations that receive the two ultimate skills of fighter `index`; SetUltMotions does the same for the body.
void Mob::SetBorrowedUltimates(const MobPlayerSetup* setup, MobCharacterFiles* files, int index, const MobPlayerSetup* owner, MobCharacterFiles* otherFiles) {
    struct Entry {
        int m_slot00;     // skill slot
        int m_motion04;   // the fighter's own animations for it
        int m_common08;   // animations of the other file when it has no special ones
        int m_special0c;  // first of the special ones
    };
    const Entry entries[2] = {{4, 8, 13, 16}, {5, 9, 24, 27}};
    if (files == nullptr || otherFiles == nullptr) {
        return;
    }
    MobBcsFile* own = files->m_bcs00;
    if (own == nullptr || otherFiles->m_bcs00 == nullptr || static_cast<unsigned int>(index) > 13) {
        return;
    }
    int self = m_index44;
    void* table = const_cast<Eva::EAN_HEADER*>(g_mob_files->Func113D60(2));
    MobBattleSys* sys = g_mob_battle_sys;
    for (int i = 0; i < 2; ++i) {
        const Entry& entry = entries[i];
        sys->Func158080(self, i, index, 0);
        const short* skills = owner->m_skills34;
        Mob* mob = static_cast<unsigned int>(index) < 14 ? sys->m_mobs3a58[index] : nullptr;
        if (mob != nullptr && mob->m_stats0b0.HasPartner() != 0) {
            Mob* partner = mob->m_stats0b0.GetPartner();
            if (partner != nullptr) {
                skills = sys->GetSetupOf(partner->m_index44)->m_skills34;
            }
        }
        const short* id = &skills[entry.m_slot00];
        if (*id == -1) {
            continue;
        }
        const MobStatsB0::SkillData* skill = MobFindSkillData(entry.m_slot00, *id);
        if (skill == nullptr) {
            continue;
        }
        const MobUltMotions* motions = MobFindUltMotions(table, skill);
        if (motions == nullptr) {
            continue;
        }
        if (MobIsAvatar(setup->m_chara00) != 0) {
            const MobBcsHeader* header = own->m_header08;
            if (header == nullptr) {
                continue;
            }
            int common = entry.m_common08;
            const Eva::EAN_HEADER* animations = otherFiles->Func113D60(common);
            if (header->m_value2d == 1) {
                const Eva::EAN_HEADER* own1 = otherFiles->Func113D60(common + 1);
                if (own1 != nullptr) {
                    animations = own1;
                }
            } else if (header->m_value2c == 4) {
                const Eva::EAN_HEADER* own2 = otherFiles->Func113D60(common + 2);
                if (own2 != nullptr) {
                    animations = own2;
                }
            }
            if (animations != nullptr) {
                m_borrowedSequencers5b0[index][entry.m_slot00] = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
            }
        } else {
            int kind = 0;
            const Eva::EAN_HEADER* animations = nullptr;
            for (int j = 0; j < 2; ++j) {
                int slot = entries[j].m_slot00;
                if (MobSameSkill(*id, setup->m_skills34[slot]) != 0) {
                    const Eva::EAN_HEADER* found = files->Func113D60(entries[j].m_motion04);
                    if (found != nullptr) {
                        kind = setup->m_values7c[slot];
                        animations = found;
                    }
                }
            }
            if (animations == nullptr) {
                int special = 0;
                for (int k = 0; k < 8; ++k) {
                    int model = motions->m_modelsa0[k];
                    if (model >= 0 && model == m_stats0b0.m_model0c) {
                        animations = otherFiles->Func113D60(entry.m_special0c + special);
                        if (animations != nullptr) {
                            kind = 1;
                            goto found;
                        }
                    }
                    ++special;
                }
                kind = 0;
                animations = otherFiles->Func113D60(entry.m_common08);
            }
        found:
            m_borrowedSequencers5b0[index][entry.m_slot00] = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
            sys->Func158080(self, i, index, kind);
        }
    }
}

// 0x1400da1b0: puts another ultimate skill (slot 4 or 5) in place, or takes it away when the files hold none; GUESS: names.
int Mob::SetUltimate(int slot, const MobSkillFiles* files) {
    if (files == nullptr) {
        return 0;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr || static_cast<unsigned int>(slot - 4) > 1) {
        return 0;
    }
    int index = m_index44;
    if (files->m_data00 != nullptr) {
        sys->Func157C60(index, slot, files->m_values0c[index]);
        sys->Func157C90(index, slot, files->m_values44[index]);
        m_sub11d0.m_sets50[slot] = files->m_actions160;
        m_state4e8->m_commandsd58[slot] = files->m_commands168;
        if (static_cast<unsigned int>(slot) <= 8) {
            m_skillFiles500[slot] = files->m_file170;
        }
        const Eva::EAN_HEADER* animations = files->m_animationsf0[index];
        if (animations != nullptr) {
            if (m_skillSequencers550[slot] != nullptr) {
                delete m_skillSequencers550[slot];
                m_skillSequencers550[slot] = nullptr;
            }
            m_skillSequencers550[slot] = reinterpret_cast<MobSequencer*>(Eva::CreateAnimationSequencer(animations));
        }
        const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills())[slot].m_data00 = files->m_data00;
        const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills())[slot].m_rate08 = files->m_rate08;
        m_obj9d8->Func115CC0(slot, files->m_data00);
        m_obj9d8->Func115D70();
        if (m_body4d8 != nullptr) {
            m_body4d8->vf24(static_cast<short>(slot + 12), files->m_motions80[index]);
        }
    } else {
        MobStatsB0::SkillData* old = const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills())[slot].m_data00;
        if (old != nullptr) {
            sys->Func157C60(index, slot, 0);
            sys->Func157C90(index, slot, 0);
            m_sub11d0.m_sets50[slot] = nullptr;
            m_state4e8->m_commandsd58[slot] = nullptr;
            if (static_cast<unsigned int>(slot) <= 8) {
                m_skillFiles500[slot] = nullptr;
            }
            if (m_skillSequencers550[slot] != nullptr) {
                delete m_skillSequencers550[slot];
            }
            m_skillSequencers550[slot] = nullptr;
            const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills())[slot].m_data00 = nullptr;
            const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills())[slot].m_rate08 = 0.0f;
            m_obj9d8->Func117050(slot, old);
            if (m_body4d8 != nullptr) {
                m_body4d8->vf25(slot + 12);
            }
        }
    }
    MobGoalObj* goal = sys->GetGoalObj();
    if (goal != nullptr) {
        goal->m_sub1ba70.Func1E1780(m_index44);
    }
    return 1;
}

// 0x1400da660: loads one skill from another set of files; 1 when there was one.
int Mob::FuncDA660(int slot, int set) {
    if (static_cast<unsigned int>(slot) > 8) {
        return 0;
    }
    MobBattleSys* sys = g_mob_battle_sys;
    if (sys == nullptr) {
        return 0;
    }
    int index = m_index44;
    MobCharacterFiles* files = sys->GetFormFiles(index, set);
    if (files == nullptr) {
        return 0;
    }
    const MobPlayerSetup* setup = sys->GetSetup(index);
    int id = set == 4 ? setup->m_skills46[slot] : setup->m_skills34[slot];
    Func0D86E0(files, slot, id);
    int loaded = 0;
    if (id >= 0) {
        if (MobSkillHasFile(id, 0x1000) != 0) {
            m_sub11d0.m_sets28[4] = files->Func113D40(4);
        }
        sys->Func157C90(index, slot, MobSkillFunc262CA0(slot, id, m_stats0b0.m_model0c));
        sys->Func157C60(index, slot, MobSkillFunc262930(slot, id, m_stats0b0.m_model0c));
        m_obj9d8->Func115D70();
        MobBody* body = m_body4d8;
        if (body != nullptr) {
            MobBcsFile* bcs = files->m_bcs00;
            if (bcs != nullptr) {
                int part = slot + 12;
                body->vf24(static_cast<short>(part), bcs->GetMotion(part));
            }
        }
        loaded = 1;
    }
    const MobCommandTable* commands = files->Func113D80(0);
    if (commands != nullptr && m_state4e8 != nullptr) {
        reinterpret_cast<Command*>(m_state4e8)->SetBaseBcm(reinterpret_cast<BcmFile*>(const_cast<MobCommandTable*>(commands)));
    }
    return loaded;
}

// 0x1400dd130: starts the clash of two fighters that aim at each other, stand within 3 and hit at once; GUESS: name.
void Mob::TryClash() {
    Mob* target = m_sub1fd0.GetTarget();
    if (IsRemoteKind()) {
        return;
    }
    if (target == nullptr || this != target->m_sub1fd0.GetTarget()) {
        return;
    }
    int state = m_sub11d0.m_state3f0;
    if (state == 0x41 || target->m_sub11d0.m_state3f0 == 0x41 || (m_flags58 & 3) != 0) {
        return;
    }
    if (static_cast<unsigned int>(state - 0x33) <= 1 || m_sub11d0.m_previousState3f4 == 0x34 ||
        static_cast<unsigned int>(target->m_sub11d0.m_state3f0 - 0x33) <= 1 || target->m_sub11d0.m_previousState3f4 == 0x34) {
        return;
    }
    if (static_cast<unsigned int>(m_sub1fd0.m_kind31c - 0xb) <= 1 || static_cast<unsigned int>(target->m_sub1fd0.m_kind31c - 0xb) <= 1) {
        return;
    }
    if (GetSkillType() >= 0 || target->GetSkillType() >= 0 || m_mode40 == 3 || target->m_mode40 == 3) {
        return;
    }
    Eva::EmVector way = m_pos1a70 - target->m_pos1a70;
    if (MobLengthSquared(way) > 9.0f) {
        return;
    }
    int same = 0;
    if (m_clash2710 != 0 && m_clashIndex2714 == target->m_index44) {
        same = 1;
    }
    if (!(MobStateFunc120650(state) != 0 && MobStateFunc120650(target->m_sub11d0.m_state3f0) != 0 && m_link1e20[0] == target &&
          target->m_link1e20[0] == this && m_value2720 != 0 && target->m_value2720 != 0) &&
        same == 0) {
        return;
    }
    StartClash(target);
    if (g_mob_network->Func1FDA40() != 0) {
        int index = target->m_index44;
        m_flags70 |= 0x40;
        m_clashPartner2718 = index;
    }
}

// 0x1400e04d0: works out the step of the frame: what the fighter moved, what is left of the last push, warps.
void Mob::Func0E04D0() {
    if ((m_flags54 & 0x2000) != 0) {
        m_vec1ad0 = Eva::EmMathConst::vW;
        return;
    }
    if (g_mob_battle_sys->Func156120(this) != 0) {
        m_vec1ad0 = Eva::EmMathConst::vW;
        return;
    }
    if (m_sub11d0.m_state3f0 == 0x34) {
        m_vec1b60 = Eva::EmMathConst::vZero;
    } else {
        const Eva::EmVector* push = &Eva::EmMathConst::vZero;
        for (int i = 0; i < 8; ++i) {
            if (m_contacts1b30[i] > 0) {
                push = &m_vec1b20;
                break;
            }
        }
        m_vec1b60 = m_vec1b60 * 0.8f + *push * 0.2f;
    }
    MobBodyAnim* anim = m_body4d8->vf104(-1);
    if (anim != nullptr && (anim->m_flags48 & 7) != 0 &&
        (m_sub11d0.m_state3f0 != 0x34 || (m_sub_a10.m_value50 == 0 && m_sub_a10.m_value80 == 0))) {
        m_vec1ad0 = (m_pos1a70 - m_previousPos1a80) + GetRootMotion();
    } else {
        m_vec1ad0 = m_pos1a70 - m_previousPos1a80;
    }
    if (m_vec1ad0.x * m_vec1ad0.x + m_vec1ad0.y * m_vec1ad0.y + m_vec1ad0.z * m_vec1ad0.z != 0.0f) {
        Eva::EmVector push = m_vec1b60;
        MobNormalize(&push, std::sqrt(MobLengthSquared(push)));
        Eva::EmVector step = m_vec1ad0;
        MobNormalize(&step, std::sqrt(MobLengthSquared(step)));
        float along = step.y * push.y + step.x * push.x + step.z * push.z;
        if (along < 0.0f) {
            m_vec1ad0 = m_vec1b60 + m_vec1ad0 * (along + 1.0f);
        } else {
            m_vec1ad0 = m_vec1b60 + m_vec1ad0;
        }
    } else {
        m_vec1ad0 = m_vec1b60;
    }
    if (m_sub1bf0.m_value04 > 0 && (static_cast<unsigned int>(GetControlKind()) <= 1 || MobFunc120BD0(this) != 0)) {
        m_vec1ad0 = m_vec1b60 = Eva::EmMathConst::vZero;
        Func0E8EC0(FixedToFloat(m_startFrame84));
    }
    if (m_value1bc0 > 0.0f) {
        m_vec1ad0 = m_vec1b60 = Eva::EmMathConst::vZero;
        Func0E87F0(FixedToFloat(m_startFrame84));
    }
    Func0EA1B0();
    m_vec1ad0 = m_vec1ad0 * m_sub2328.m_scale28;
}

// 0x1400e1590: the state for a hit code, 0 for none.
int Mob::Func0E1590(int code, unsigned __int64 command, MobHitEntry* entry) {
    if (vf81() == 0) {
        return 0;
    }
    switch (code) {
    case -1: case 0: case 0x1d: case 0x20: case 0x21: case 0x22:
        if (vf62() == 0) {
            return 0;
        }
        return GetGuardedState(command, entry);
    case 1:
        if (vf62() != 0) {
            return GetGuardedState(command, entry);
        }
        return 0x15;
    case 2:
        return 0x16;
    case 3:
        if (vf62() != 0) {
            return GetGuardedState(command, entry);
        }
        return MobStateFunc120BB0(m_sub11d0.m_state3f0) != 0 ? 0x14 : 0x13;
    case 4:
        if (vf62() != 0) {
            return GetGuardedState(command, entry);
        }
        return 0x17;
    case 5: case 6: case 8: case 0x15:
        return 0x1f;
    case 7: case 0x14: case 0x19: case 0x1a: case 0x1b: case 0x1c:
        return 0x20;
    case 9:
        return 0x21;
    case 0xb:
        if (vf62() == 0) {
            return 0x23;
        }
        return GetGuardedState(command, entry);
    case 0xc:
        if ((m_immune6c & 0x10000) != 0) {
            return 0;
        }
        return 0x27;
    case 0xd:
        return 0x24;
    case 0xe:
        if ((m_immune6c & 0x20000) != 0) {
            return 0;
        }
        return 0x28;
    case 0xf:
        if ((m_immune6c & 0x40000) != 0) {
            return 0;
        }
        return 0x29;
    case 0x10:
        if ((m_immune6c & 0x80000) != 0) {
            return 0;
        }
        return 0x2a;
    case 0x11:
        if ((m_immune6c & 0x100000) != 0) {
            return 0;
        }
        return 0x2b;
    case 0x1f:
        if ((m_immune6c & 0x200000) != 0) {
            return 0;
        }
        return 0x2c;
    case 0x12:
        return 0x2e;
    case 0x13:
        return 0x2f;
    case 0x16:
        return 0x18;
    case 0x17:
        if (vf62() != 0) {
            return GetGuardedState(command, entry);
        }
        return 0x30;
    case 0x18:
        return 0x25;
    case 0x1e:
        if (vf62() != 0) {
            return GetGuardedState(command, entry);
        }
        return 0x51;
    }
    return 0;
}

// 0x1400e2620: plays the effects and the sounds of a hit.
void Mob::Func0E2620(MobHitRecord* record, unsigned __int64 command, MobHitEntry* entry, int code, int where, int blocked, int broken, int freed, int stays) {
    if (record == nullptr || entry == nullptr) {
        return;
    }
    if (blocked != 0 && (vf77(-1) == 6 || vf77(-1) == 7)) {
        return;
    }
    int effect = entry->m_value0c;
    int bone = entry->m_value0e;
    vf84(blocked, broken, stays, command, entry, where, code, &effect, &bone);
    entry->m_value0c = static_cast<short>(effect);
    entry->m_value0e = static_cast<short>(bone);
    if (effect == 2 || effect == 3 || effect == 10 || effect == 11) {
        if (record->m_kindd8 == 1 && effect == 10) {
            MobQuestSys* quest = g_mob_quest_sys;
            if (quest != nullptr) {
                Eva::EmVector pos = m_pos1a70;
                int arg = record->m_valuec0;
                if (quest->IsRule6()) {
                    quest->GetStyleA18()->PlayEffect(10, bone, pos, &m_dir1cd0, 0, arg);
                }
            }
        } else {
            Mob* attacker = record->m_other48;
            if (attacker != nullptr) {
                MobObj9D8* obj = attacker->m_obj9d8;
                if (obj != nullptr) {
                    obj->m_skillSlot178 = record->m_skillSlot80;
                    Eva::EmVector dir;
                    dir.v = _mm_loadu_ps(reinterpret_cast<const float*>(&m_dir1cd0));
                    obj->Func116030(entry, command, m_pos1a70, dir);
                    obj->m_skillSlot178 = -1;
                }
            }
        }
    } else {
        m_obj9d8->m_skillSlot178 = record->m_skillSlot80;
        m_obj9d8->Func115E30(entry, command);
        m_obj9d8->m_skillSlot178 = -1;
    }
    MobStatusEffects* effects = reinterpret_cast<MobStatusEffects*>(entry);
    for (int i = 0; i < 3; ++i) {
        MobStatusEffects::Entry& shown = effects->m_entries10[i];
        if (shown.m_effect00 < 0) {
            continue;
        }
        if (static_cast<unsigned int>(m_mode40 - 1) <= 1) {
            switch (code) {
            case 0xc: case 0xe: case 0xf: case 0x10: case 0x11: case 0x1f:
                if (blocked != 0) {
                    shown.m_place04 = 0;
                    shown.m_bone02 = 0;
                    shown.m_effect00 = 0x21;
                }
                continue;
            }
        } else if (entry->m_code00 == 0x22) {
            continue;
        }
        vf83(blocked, broken, stays, where, reinterpret_cast<unsigned char*>(&shown.m_place04), &shown.m_bone02, &shown.m_effect00);
    }
    if (freed == 0) {
        Func0E1C30(record, effects);
    }
}

// 0x1400e2b30: GUESS: name.
int Mob::HasBadStatus() {
    if ((vf77(-1) >= 1 && vf77(-1) <= 7) || vf77(-1) == 0xf || vf77(-1) == 0x10 || vf77(-1) == 0x19 || vf77(-1) == 0x11 ||
        vf77(-1) == 0x12 || vf77(-1) == 0x13 || vf77(-1) == 0x14 || vf77(-1) == 0x15 || vf77(-1) == 0x16 || vf77(-1) == 0x17 ||
        vf77(-1) == 0x18) {
        return 1;
    }
    return 0;
}

// 0x1400e87f0: moves along the curve of a dash at +0x1ba0, until it ends or meets a wall.
void Mob::Func0E87F0(float frames) {
    if (vf62() != 0 || m_value1bc0 <= 0.0f) {
        ClearDash();
        return;
    }
    Eva::EmVector start = m_vec1ba0;
    Eva::EmVector center = GetCenterInline();
    m_dashTime1bc4 += frames;
    Eva::EmVector end = m_vec1bb0;
    end.y += (m_pos1a70 - center).y;
    Eva::EmVector control = (end - start) * 0.5f + start;
    m_vec1bd0 = control;
    Eva::EmVector pos = Eva::EmMathConst::vW;
    MobBezier(&pos, &start, &control, &end, m_dashTime1bc4 / m_value1bc0);
    Eva::EmVector from = m_snapshot400.m_pos00;
    Eva::EmVector to = pos;
    int i = 0;
    for (; i < 5; ++i) {
        if (SweepStep(&from, &to, 0x1f, 0.9f) == 0) {
            break;
        }
    }
    if (i < 5) {
        SetPos(&to, 0);
    } else {
        m_vec1ad0 = pos - m_pos1a70;
    }
    Eva::EmVector way = m_vec1bb0 - GetCenterInline();
    if (m_dashBackwards8c == 1) {
        Eva::EmVector back(-way.x, -way.y, -way.z, -way.w);
        SetDirInline(&back, 1);
    } else {
        SetDirInline(&way, 1);
    }
    float pitch;
    MobDirToAngles(&way, nullptr, &pitch, nullptr);
    switch (m_sub11d0.m_bacId0b8) {
    case 0xa9: case 0x116: case 0x118:
        pitch = -pitch;
        break;
    case 0x119: case 0x11a:
        pitch = 0.0f;
        break;
    }
    SetPitchInline(pitch);
    UpdateGrounded();
    float reach = m_body4d8->vf97() * 0.5f;
    if (reach < 0.5f) {
        reach = 0.5f;
    }
    Eva::EmVector ahead = m_vec1bb0 - m_pos1a70;
    Eva::EmVector wall;
    if (FindWall(reach, &ahead, &wall) != 0) {
        SetDirInline(&wall, 1);
        ClearDash();
        m_value1e40 = 0;
        m_value1e48 = 0;
        m_value1e38 = 0;
        ChangeState(0x22);
    } else if (m_value1bc0 <= m_dashTime1bc4) {
        ClearDash();
    }
}

// 0x1400e8ec0: moves along the path of a warp at +0x1bf0 to the fighter aimed at.
void Mob::Func0E8EC0(float frames) {
    MobSub1BF0& path = m_sub1bf0;
    int kind = path.m_kind00;
    unsigned int flags = path.m_flags02;
    Mob* target = m_sub1fd0.GetTarget();
    const MobPathGoal* object = nullptr;
    if (target == nullptr && (flags & 0x40) != 0 && g_mob_quest_sys != nullptr && g_mob_quest_sys->IsRule6() &&
        m_sub1fd0.Func10F260() != nullptr) {
        object = static_cast<const MobPathGoal*>(m_sub1fd0.Func10F260());
    }
    if (vf62() != 0 || (target == nullptr && object == nullptr) || static_cast<float>(path.m_value04) <= 0.0f) {
        path.Reset();
        return;
    }
    Eva::EmVector start = path.m_start30;
    Eva::EmVector end = path.m_end40;
    Eva::EmVector goal = Eva::EmMathConst::vW;
    if (target != nullptr) {
        goal = target->GetCenterInline();
        if (static_cast<unsigned int>(target->m_mode40 - 1) <= 1 || target->m_sub1fd0.m_kind31c == 0xc) {
            goal = m_sub1fd0.Func10EEF0();
        }
        if (static_cast<unsigned int>(target->GetControlKind()) <= 1 || target->m_value273c != 0) {
            Eva::EmVector speed = target->m_velocity1a90;
            const Eva::EmVector& zero = Eva::EmMathConst::vZero;
            if (!(speed.x == zero.x && speed.y == zero.y && speed.z == zero.z && 0.0f == zero.w)) {
                path.m_velocity90 = target->m_velocity1a90;
            }
        }
    }
    if (object != nullptr) {
        goal = object->m_posd0;
    }
    int curved = 0;
    int timed = 0;
    switch (kind) {
    case 1:
        if ((flags & 2) == 0 && static_cast<float>(path.m_lead08 + path.m_value04) <= path.m_time50) {
            path.Reset();
            return;
        }
        path.m_end40 = goal;
        if (MobIsZero(&path.m_offset20) == 0) {
            Eva::EmVector offset = path.m_offset20;
            Eva::EmVector way = path.m_velocity90;
            if (MobLengthSquared(way) > 0.0f) {
                MobNormalize(&way, std::sqrt(MobLengthSquared(way)));
                offset = MobPathOffset(offset, way);
            } else {
                if (target != nullptr) {
                    offset = ::MobTransform(offset, target->m_snapshot400.m_rotation70);
                }
                if (object != nullptr) {
                    way = path.m_start30 - goal;
                    way.y = 0.0f;
                    MobNormalize(&way, std::sqrt(way.x * way.x + way.z * way.z));
                    offset = MobPathOffset(offset, way);
                }
            }
            path.m_end40 = goal + offset;
        }
        curved = 1;
        break;
    case 3:
        if ((flags & 2) == 0 && static_cast<float>(path.m_lead08 + path.m_value04) <= path.m_time50) {
            path.Reset();
            return;
        }
        curved = 1;
        break;
    case 0:
    case 2:
        // Where the target will be when the path ends; a warp of its own leaves the old end in place.
        if (!(kind == 0 && target != nullptr && path.m_warps5c != target->m_unk2730)) {
            path.m_end40 = goal;
            if (kind == 0) {
                Eva::EmVector step = path.m_velocity90 * (static_cast<float>(path.m_lead08) - path.m_time50);
                float ceiling = 0.0f;
                if (target != nullptr && target->m_owned4e0 != nullptr) {
                    ceiling = target->m_owned4e0->m_ceilingHeightb4;
                }
                if (object != nullptr) {
                    ceiling = path.m_ceilingb0;
                }
                if (step.y + goal.y > ceiling) {
                    step = step * (step.y != 0.0f ? (ceiling - goal.y) / step.y : 1.0f);
                }
                path.m_end40 = goal + step;
                path.m_end40.w = 1.0f;
            }
            if (MobIsZero(&path.m_offset20) == 0) {
                Eva::EmVector offset = path.m_offset20;
                Eva::EmVector way = path.m_velocity90;
                if (kind != 0) {
                    way = path.m_dest60 - path.m_start30;
                }
                MobNormalize(&way, std::sqrt(MobLengthSquared(way)));
                if (way.y > 0.95f || way.y < -0.95f) {
                    if (target != nullptr) {
                        way = target->Forward();
                    }
                    if (object != nullptr) {
                        way = path.m_dira0;
                    }
                    MobNormalize(&way, std::sqrt(MobLengthSquared(way)));
                }
                path.m_end40 = path.m_end40 + MobPathOffset(offset, way);
            }
        }
        timed = 1;
        break;
    }
    if (curved != 0) {
        end = path.m_end40;
        end.y += (m_pos1a70 - GetCenterInline()).y;
        path.m_control70 = (end - start) * 0.5f + start;
    }
    if (timed != 0 && (flags & 2) == 0 && path.m_time50 >= static_cast<float>(path.m_value04) &&
        path.m_time50 >= static_cast<float>(path.m_lead08)) {
        path.Reset();
        return;
    }

    Eva::EmVector control = path.m_control70;
    Eva::EmVector pos = Eva::EmMathConst::vW;
    path.m_time50 += frames;
    if ((flags & 2) != 0) {
        // At a constant speed: goes on in hundredths until the way of the frame is behind it.
        unsigned int step = path.m_step80;
        float reach = frames * path.m_speed04;
        float length = 0.0f;
        MobBezier(&pos, &start, &control, &end, static_cast<float>(step) / static_cast<float>(g_mob_path_steps));
        for (++step; step <= g_mob_path_steps; ++step) {
            Eva::EmVector next = Eva::EmMathConst::vW;
            MobBezier(&next, &start, &control, &end, static_cast<float>(step) / static_cast<float>(g_mob_path_steps));
            ++path.m_step80;
            length += std::sqrt(MobLengthSquared(next - pos));
            pos = next;
            if (length >= reach) {
                break;
            }
        }
    } else {
        MobBezier(&pos, &start, &control, &end, path.m_time50 / static_cast<float>(path.m_value04));
    }
    if ((flags & 8) != 0) {
        // One bone of the fighter meets one of the target.
        int bone = path.m_bone0c;
        int targetBone = path.m_targetBone10;
        if (m_body4d8 != nullptr && static_cast<unsigned int>(bone) <= 0x22) {
            Eva::EmVector place = Eva::EmMathConst::vW;
            m_body4d8->vf66(&place, bone);
            pos = pos + (m_pos1a70 - place);
        }
        if (target != nullptr && target->m_body4d8 != nullptr && static_cast<unsigned int>(targetBone) <= 0x22) {
            Eva::EmVector place = Eva::EmMathConst::vW;
            target->m_body4d8->vf66(&place, path.m_targetBone10);
            pos = pos + (place - goal);
        }
    }

    Eva::EmVector from = m_snapshot400.m_pos00;
    Eva::EmVector to = pos;
    int blocked = 0;
    if (kind == 3) {
        Eva::EmVector low = m_snapshot400.m_pos00;
        Eva::EmVector high(from.x, from.y + 1.0f, from.z, from.w);
        Eva::EmVector normal = Eva::EmMathConst::vW;
        float share = 0.0f;
        if (MobBodyCastRay(m_owned4e0->GetBody(), &low, &high, 0x1e, nullptr, &normal, &share) != 0) {
            from = (share > 0.0f ? (high - low) * share + low : from) + normal * 0.1f;
        }
        for (int i = 0; i < 5; ++i) {
            blocked = SweepStep(&from, &to, 0x1e, 0.1f);
            if (blocked == 0) {
                pos = to;
                break;
            }
        }
        to = pos;
    }
    int hit = 0;
    for (int i = 0; i < 5; ++i) {
        hit = SweepStep(&from, &to, 0x1f, 0.9f);
        if (hit == 0) {
            pos = to;
            break;
        }
    }
    if (blocked == 0 && hit == 0) {
        SetPos(&pos, 0);
    } else {
        m_vec1ad0 = pos - m_pos1a70;
    }
    if ((flags & 1) != 0) {
        Eva::EmVector way = goal - GetCenterInline();
        SetDirInline(&way, 0);
    }
    if ((flags & 4) != 0) {
        Eva::EmVector way = goal - GetCenterInline();
        float pitch = 0.0f;
        MobDirToAngles(&way, nullptr, &pitch, nullptr);
        SetPitchInline(-pitch);
    }
    UpdateGrounded();
}

void SetRotationXYZ(Eva::EmMatrix* m, float x, float y, float z);  // 0x1400a85b0, CameraEvent

// Makes a level direction one long (GUESS: name).
__forceinline void MobNormalizeFlat(Eva::EmVector* v) {
    float length = _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(v->x * v->x + v->z * v->z)));
    if (length != 0.0f) {
        *v = *v * (1.0f / length);
    }
}

// The rotation a, then b (GUESS: name).
__forceinline __m128 MobMultiplyRow(const __m128& row, const Eva::EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(row, row, 0xff), m.r[3]), _mm_mul_ps(_mm_shuffle_ps(row, row, 0xaa), m.r[2])),
                      _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(row, row, 0x55), m.r[1]), _mm_mul_ps(_mm_shuffle_ps(row, row, 0x00), m.r[0])));
}
__forceinline Eva::EmMatrix MobMultiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix out;
    out.r[0] = MobMultiplyRow(a.r[0], b);
    out.r[1] = MobMultiplyRow(a.r[1], b);
    out.r[2] = MobMultiplyRow(a.r[2], b);
    out.r[3] = MobMultiplyRow(a.r[3], b);
    return out;
}

// 0x1400c73e0: the fighter nearest to the own one.
void MobNearestSearch::Find() {
    Mob* self = m_self00;
    if (self == nullptr) {
        return;
    }
    float best = 1e+07f;
    for (int i = 0; i < 14; ++i) {
        Mob* mob = m_mobs08[i];
        if (mob == nullptr || mob == self) {
            continue;
        }
        float distance = MobLengthSquared(self->m_pos1a70 - mob->m_pos1a70);
        if (distance >= best) {
            continue;
        }
        best = distance;
        m_nearest78 = mob;
    }
}

// 0x1400c7460: the same, among those that aim at the own one.
void MobNearestSearch::FindAiming() {
    Mob* self = m_self00;
    if (self == nullptr) {
        return;
    }
    float best = 1e+07f;
    for (int i = 0; i < 14; ++i) {
        Mob* mob = m_mobs08[i];
        if (mob == nullptr || mob == self) {
            continue;
        }
        if (mob->m_sub1fd0.GetTarget() != self) {
            continue;
        }
        float distance = MobLengthSquared(self->m_pos1a70 - mob->m_pos1a70);
        if (distance >= best) {
            continue;
        }
        best = distance;
        m_nearest78 = mob;
    }
}

// The way that a path is offset along: the given one, or else where the target looks or the goal lies (GUESS: name).
__forceinline Eva::EmVector MobPathWay(Eva::EmVector way, const MobVec4* targetDir, const Eva::EmVector* goalDir) {
    if (MobLengthSquared(way) <= 0.0f) {
        if (targetDir != nullptr) {
            way = *reinterpret_cast<const Eva::EmVector*>(targetDir);
        }
        if (goalDir != nullptr) {
            way = *goalDir;
        }
    }
    MobNormalize(&way, MobLength(way));
    return way;
}

inline MobSub1BF0::MobSub1BF0() {
    m_kind00 = 0;
    m_flags02 = 0;
    m_value04 = 0;
    m_lead08 = 0;
    m_bone0c = 0;
    m_targetBone10 = 0;
    m_offset20 = Eva::EmMathConst::vZero;
    Reset();
}

inline MobSub1CF0::MobSub1CF0() {
    std::memset(m_pad08, 0, sizeof(m_pad08));
    Reset();
}

inline MobSub1D04::MobSub1D04() {
    *reinterpret_cast<int*>(m_pad00 + 0x0c) = 0;
    Reset();
    m_splashFrames10 = 0;
}

inline MobSub1FD0::MobSub1FD0() {
    *reinterpret_cast<Mob**>(m_pad000) = nullptr;
    unsigned char* self = reinterpret_cast<unsigned char*>(this);
    new (self + 0x28) XG::Monitor(0);
    *reinterpret_cast<void**>(self + 0x08) = ::operator new[](0x40, nullptr, -1, nullptr);
    *reinterpret_cast<unsigned __int64*>(self + 0x10) = 0x10;
    *reinterpret_cast<unsigned __int64*>(self + 0x18) = 0xf;
    *reinterpret_cast<int*>(self + 0x20) = 1;
    m_target050 = nullptr;
    m_value058 = -1;
    *reinterpret_cast<Mob**>(self + 0x60) = nullptr;
    *reinterpret_cast<int*>(self + 0x68) = -1;
    std::memset(self + 0xe0, 0, 0x48);
    MobAimHistoryInit(self + 0x178);
    MobAimSlotsInit(self + 0x1b0, 9);
    std::memset(self + 0x1e8, 0, 0x18);
    new (self + 0x200) XG::Monitor(0);
    Func10F740();
    m_count314 = 0;
    m_value324 = 0;
}

inline MobSub6430::MobSub6430() {
    Func274710();
    *reinterpret_cast<int*>(m_pad0dc) = -1;
    m_value0e0 = 0;
    m_portraitWait114 = 0;
    m_value128 = 0;
    m_value12c = 0;
    m_value130 = 0;
    m_value134 = 1;
    m_value138 = -1;
    *reinterpret_cast<int*>(m_pad13c) = 1;
    m_value140 = 1.0f;
    m_vec150.Set(Eva::EmMathConst::vZero);
    *reinterpret_cast<int*>(m_pad160) = 0;
    m_flag164 = 0;
    m_value168 = 0;
    m_overridden16c = 0;
    std::memset(m_override170, 0, sizeof(m_override170));
    m_overrideSlot1e0 = -1;
    m_value1e4 = -1;
    m_value1e8 = 0;
    m_value1ec = -1;
    m_value1f0 = 0;
    m_value1f8 = -1;
    m_value1fc = -1;
    m_value200 = 1;
    m_swayCost204 = 0.0f;
    m_value208 = 0.0f;
    m_counter20c.m_level00 = 0;
    m_counter20c.m_super04 = 0;
    m_counter20c.m_ultimate08 = 0;
    m_id218 = -1;
    m_id21c = -1;
    m_value220 = 0.0f;
    m_value224 = 0;
    m_super228 = 0;
    m_ultimate22c = 0;
    m_awoken230 = 0;
    m_value234 = 0;
    m_counter238.m_level00 = 0;
    m_counter238.m_super04 = 0;
    m_counter238.m_ultimate08 = 0;
    *reinterpret_cast<int*>(m_pad244) = 0;
}

// 0x1400bf180: the starting values. What another reset sets again is set by vf14, which runs last.
Mob::Mob(const MobPlace& place, int controlKind) {
    m_mode40 = place.m_mode00;
    m_index44 = place.m_index04;
    m_setupFlags48 = place.m_setupFlags08;
    *reinterpret_cast<int*>(m_pad004c) = place.m_value0c;
    m_controlKind50 = controlKind;
    m_startFrame84 = 0;
    *reinterpret_cast<int*>(m_pad0088) = 0;
    MobStatsB0::Skill* skills = const_cast<MobStatsB0::Skill*>(m_stats0b0.GetSkills());
    for (int i = 0; i < 9; ++i) {
        skills[i].m_data00 = nullptr;
        skills[i].m_rate08 = 0.0f;
    }
    m_files4d0 = nullptr;
    m_body4d8 = nullptr;
    m_owned4e0 = nullptr;
    m_state4e8 = nullptr;
    m_sequencer548 = nullptr;
    m_sequencer598 = nullptr;
    m_sequencer5a0 = nullptr;
    m_sequencer5a8 = nullptr;
    m_portraitFrames9a0 = 0;
    m_portrait_drawn9d4 = 0;
    m_obj9d8 = nullptr;
    m_vfx9e0.m_obj10 = nullptr;
    m_vfx9e0.m_obj18 = nullptr;
    m_vfx9e0.m_obj20 = nullptr;
    m_bad_status.m_relation1e8 = nullptr;
    m_bad_status.m_hook1f0 = nullptr;
    m_bad_status.m_obj1f8 = nullptr;
    m_bad_status.m_obj200 = nullptr;
    m_bad_status.m_obj208 = nullptr;
    m_bad_status.m_obj210 = nullptr;
    m_sub11d0.m_pointer6b0 = nullptr;
    m_value1a50 = 0;
    m_value1b50 = 0;
    m_value1b90 = 0;
    m_vec1ba0 = Eva::EmMathConst::vW;
    m_vec1bb0 = Eva::EmMathConst::vW;
    m_value1bc0 = 0.0f;
    m_value1bc4 = 0;
    m_vec1bd0 = Eva::EmMathConst::vW;
    m_value1be0 = 0;
    m_rateFrames2728 = 0;
    new (&m_netHit2740) MobNetHit();
    new (&m_netHit277c) MobNetHit();
    m_sendWait27c4 = 30;
    m_lastStats27c8 = 0;
    m_slot27cc = -1;
    m_lostSessions280c = 0;
    m_value2810 = 0;
    m_value2814 = 1.0f;
    m_value2830 = 1.0f;
    m_value2834 = 0;
    m_value2838 = 0;
    m_value286c = 0.0f;
    *reinterpret_cast<int*>(m_pad6688) = -1;
    m_value668c = -1;
    m_value6690 = -1;
    m_value6694 = 0.0f;
    *reinterpret_cast<int*>(m_pad6698) = -1;
    m_stageReturning669c = 0;
    m_stageReturnTime66a0 = 0.0f;
    m_stageReturnTotal66a4 = 0.0f;
    std::memset(m_pad66ac, 0, 0x10);
    reinterpret_cast<MobVec4*>(m_pad66ac + 0x14)->Set(Eva::EmMathConst::vZero);
    m_value66d0 = -1;
    m_value66d4 = 0;
    m_effect29On66d8 = 0;
    std::memset(m_sub11d0.m_states3f8, 0, sizeof(m_sub11d0.m_states3f8));
    std::memset(m_skillSequencers550, 0, sizeof(m_skillSequencers550));
    std::memset(m_borrowedSequencers5b0, 0, sizeof(m_borrowedSequencers5b0));
    for (int i = 0; i < 4; ++i) {
        m_portrait9a4[i] = 0xffffffff;
        m_portrait9b4[i] = 0xffffffff;
        m_portrait9c4[i] = 0xffffffff;
        m_sub6430.m_portraitState0e4[i][0] = 0;
        m_sub6430.m_portraitState0e4[i][1] = 0;
        m_sub6430.m_portraitState0e4[i][2] = 0;
        m_sub6430.m_portraitsDone118[i] = 0;
    }
    *reinterpret_cast<Mob**>(m_vfx9e0.m_pad08) = this;
    *reinterpret_cast<Mob**>(m_sub1fd0.m_pad000) = this;
    for (int i = 0; i < 14; ++i) {
        m_arr2358[i].SetOwner(this);
        m_arr2518[i].SetOwner(this);
        m_count26d8[i] = 0;
        m_comboDamageBy1e54[i] = 0.0f;
    }
    std::memset(m_bases2850, 0, sizeof(m_bases2850));
    *reinterpret_cast<int*>(m_pad2868) = 0;
    m_sub1888.Clear();
    for (int i = 0; i < 9; ++i) {
        m_vec18a0[i].Reserve(0x18, &m_vec18a0[i]);
        m_vec1978[i].Reserve(0x18, &m_vec1978[i]);
        m_vec18a0[i].m_end = m_vec18a0[i].m_begin;
        m_vec1978[i].m_end = m_vec1978[i].m_begin;
    }
    m_sub1d40.Clear();
    std::memset(m_stats0b0.m_values314, 0, sizeof(m_stats0b0.m_values314));
    m_value66a8 = 0;
    Mob::vf14();
}

// 0x1400c0c30: adds to the damage that the fighter caused.
void Mob::AddCausedDamage(float damage) {
    m_stats0b0.m_causedDamage330 += damage;
}

// 0x1400c1160: puts the fighter on the ground or in the air as the command wants it and returns the action to run; GUESS: name.
int Mob::ResolveAction(const MobActionRef* action) {
    if (action->m_airBacId2a < 0) {
        if ((action->m_flags18 & 1) != 0) {
            SetGrounded();
        } else if ((action->m_flags18 & 2) != 0) {
            SetAirborne();
        }
    } else if (IsAirborne(action) != 0) {
        SetAirborne();
    } else {
        SetGrounded();
    }
    return Func0C8590(action);
}

// 0x1400c1aa0: moves the body to the position of the fighter; GUESS: name.
void Mob::PlaceBody() {
    GetBody()->vf59(&static_cast<const Eva::EmVector&>(m_pos1a70 - m_bodyOffset1b10));
}

// 0x1400c3ac0: shakes the camera and the controller; GUESS: name.
void Mob::StartShake(int kind) {
    if (m_bad_status.m_obj200 != nullptr) {
        reinterpret_cast<MobActionVibration*>(m_bad_status.m_obj200)->StartExtra(this, kind);
    }
}

// 0x1400cfb70: for a fighter that another player controls, what the network says about that player; GUESS: name.
int Mob::IsSessionLost() {
    if (static_cast<unsigned int>(GetControlKind()) > 1) {
        int session = m_index44;
        switch (GetControlKind()) {
        case 1:
        case 3:
            session = m_slot27cc;
            break;
        }
        if (g_mob_network->Func1FD9C0(session) != 0) {
            return 1;
        }
    }
    return 0;
}

// 0x1400d2470: moves the fighter as the movement entry of an action says, at the speed that its values give; GUESS: name.
void Mob::ApplyMovement(const BacType02Movement* movement, float seconds) {
    if (movement == nullptr) {
        return;
    }
    int state = m_sub11d0.m_state3f0;
    Eva::EmVector velocity(movement->m_velX0c, movement->m_velY10, movement->m_velZ14, 0.0f);
    Eva::EmVector accel(movement->m_accelX18, movement->m_accelY1c, movement->m_accelZ20, 0.0f);
    float rate = 1.0f;
    if (state == 2 || MobFunc120D30(this, m_sub11d0.m_bacId0b8) != 0) {
        if ((m_flags54 & 0x30) != 0) {
            rate = m_stats0b0.m_factor12c;
        } else {
            rate = m_stats0b0.m_factor128;
        }
    } else {
        state = m_sub11d0.m_state3f0;
        if (state == 4) {
            rate = m_stats0b0.m_factor12c;
        } else if (state == 6) {
            rate = m_stats0b0.m_factor12c;
        } else if (state == 5) {
            rate = m_stats0b0.m_factor12c;
        } else if (state == 8 || state == 0xb) {
            if (static_cast<unsigned int>(m_sub11d0.m_bacId0b8 - 0xd) <= 7) {
                rate = m_stats0b0.m_factor140;
            } else {
                rate = m_stats0b0.m_factor13c;
            }
        }
    }
    velocity = velocity * rate;
    Move(movement->m_flags08, &velocity, &accel, seconds - reinterpret_cast<const float&>(m_value2834));
}

// 0x1400d25f0: counts a hit of a skill for the statistics, once for each fighter that it hits; GUESS: names.
void Mob::NotifySkillHit(int index, int victim, int kind, int slot, unsigned short id) {
    if (static_cast<unsigned int>(victim) > 0xd) {
        return;
    }
    if (slot == 7) {
        m_values288c[victim] = 0;
    }
    if (m_values288c[victim] != 0) {
        return;
    }
    if (g_mob_battle_stats->Func179810(index, victim, kind, slot, id) == 0) {
        return;
    }
    if (slot != -1) {
        if (m_values288c[victim] == 0) {
            g_mob_battle_stats->Func1773A0(index, slot);
            m_values288c[victim] = 1;
        }
    } else {
        g_mob_battle_stats->Func1773A0(index, -1);
    }
}

// 0x1400d6f00: the same as Func0E5F30; GUESS: name.
void Mob::ResetBody(int flag) {
    Func0E5F30(flag);
}

// 0x1400d72e0: starts the way to the target that a homing movement follows: where it begins and ends and what bends it; GUESS: names.
void Mob::StartPath(const MobPathParam* param) {
    if (IsRemoteKind() && MobFunc120BD0(this) == 0) {
        return;
    }
    m_sub1bf0.Reset();
    if ((m_flags5c & 0x10) != 0 && m_sub_b10.Func108630() != 0) {
        if (Mob* held = m_sub_b10.Func107570()) {
            if ((m_flags68 & 0x10) != 0) {
                m_flags68 &= ~0x10u;
            }
            m_sub1fd0.Func110E60();
            MobAimAt(this, held, 0);
        }
    }
    MobPathGoal* goal = nullptr;
    Mob* target = m_sub1fd0.GetTarget();
    if (target == nullptr) {
        if ((param->m_flags02 & 0x40) == 0) {
            return;
        }
        if (g_mob_quest_sys == nullptr || g_mob_quest_sys->IsRule6() == 0) {
            return;
        }
        if (m_sub1fd0.Func10F260() == nullptr) {
            return;
        }
        goal = static_cast<MobPathGoal*>(m_sub1fd0.Func10F260());
        if (goal == nullptr) {
            return;
        }
    }
    static_cast<MobPathParam&>(m_sub1bf0) = *param;
    if (target != nullptr) {
        if ((param->m_flags02 & 8) != 0) {
            if (m_body4d8 != nullptr) {
                m_body4d8->vf66(&m_sub1bf0.m_start30, param->m_bone0c);
            }
            if (target->m_body4d8 != nullptr) {
                target->m_body4d8->vf66(&m_sub1bf0.m_dest60, param->m_targetBone10);
            }
        } else {
            if (param->m_kind00 == 3 || (param->m_flags02 & 0x20) != 0) {
                m_sub1bf0.m_start30 = GetPos();
            } else {
                m_sub1bf0.m_start30 = GetCenterInline();
            }
            if (static_cast<unsigned int>(target->m_mode40 - 1) <= 1 || target->m_sub1fd0.m_kind31c == 0xc) {
                m_sub1bf0.m_dest60 = m_sub1fd0.Func10EEF0();
            } else {
                m_sub1bf0.m_dest60 = target->GetCenterInline();
            }
        }
        m_sub1bf0.m_value54 = target->m_sub11d0.m_bacId0b8;
        m_sub1bf0.m_value58 = target->m_sub11d0.m_state3f0;
        m_sub1bf0.m_warps5c = target->m_unk2730;
        m_sub1bf0.m_velocity90 = target->m_velocity1a90;
        m_sub1bf0.m_dira0 = reinterpret_cast<const Eva::EmVector&>(target->m_dir1cd0);
        Eva::EmVector still = m_sub1bf0.m_velocity90;
        still.w = 0.0f;
        const Eva::EmVector& zero = Eva::EmMathConst::vZero;
        if (still.x == zero.x && still.y == zero.y && still.z == zero.z && still.w == zero.w) {
            still = zero;
            MobGetVelocity(target, &m_sub1bf0.m_velocity90, &still);
        }
        m_sub1bf0.m_ceilingb0 = target->m_owned4e0 != nullptr ? target->m_owned4e0->m_ceilingHeightb4 : 0.0f;
    }
    if (goal != nullptr) {
        if ((param->m_flags02 & 8) != 0) {
            if (m_body4d8 != nullptr) {
                m_body4d8->vf66(&m_sub1bf0.m_start30, param->m_bone0c);
            }
        } else if (param->m_kind00 == 3 || (param->m_flags02 & 0x20) != 0) {
            m_sub1bf0.m_start30 = GetPos();
        } else {
            m_sub1bf0.m_start30 = GetCenterInline();
        }
        m_sub1bf0.m_dest60 = goal->m_posd0;
        m_sub1bf0.m_value54 = -1;
        m_sub1bf0.m_value58 = -1;
        m_sub1bf0.m_warps5c = 0;
        m_sub1bf0.m_velocity90 = Eva::EmMathConst::vZero;
        m_sub1bf0.m_dira0 = m_sub1bf0.m_start30 - m_sub1bf0.m_dest60;
        MobNormalize(&m_sub1bf0.m_dira0, MobLength(m_sub1bf0.m_dira0));
        Eva::EmVector from = goal->m_posd0;
        Eva::EmVector to = goal->m_posd0;
        from.y += 0.5f;
        to.y += 200.0f;
        Eva::EmVector pos;
        Eva::EmVector normal;
        MobRayHit hit;
        m_sub1bf0.m_ceilingb0 = MobCastRay(&from, &to, 0x1f, &pos, &normal, &hit) != 0 ? pos.y : to.y;
    }
    switch (param->m_kind00) {
    case 0: {
        float lead = static_cast<float>(m_sub1bf0.m_lead08);
        float left = lead - m_sub1bf0.m_time50;
        left = left < 0.0f ? 0.0f : MobMin(left, lead);
        m_sub1bf0.m_end40 = m_sub1bf0.m_velocity90 * left + m_sub1bf0.m_dest60;
        m_sub1bf0.m_end40.w = 1.0f;
        Eva::EmVector to = m_sub1bf0.m_end40;
        Eva::EmVector from = m_sub1bf0.m_start30;
        float share = 0.0f;
        if (MobBodyCastRay(m_owned4e0->GetBody(), &from, &to, 0x1f, nullptr, nullptr, &share) != 0) {
            m_sub1bf0.m_end40 = (to - from) * (share * 0.9f) + from;
        }
        break;
    }
    case 1:
    case 3:
        m_sub1bf0.m_end40 = m_sub1bf0.m_dest60;
        break;
    case 2:
        m_sub1bf0.m_end40 = m_sub1bf0.m_dest60;
        m_sub1bf0.m_end40.w = 1.0f;
        break;
    }
    const Eva::EmVector& none = Eva::EmMathConst::vZero;
    if (none.x != m_sub1bf0.m_offset20.x || none.y != m_sub1bf0.m_offset20.y || none.z != m_sub1bf0.m_offset20.z || none.w != m_sub1bf0.m_offset20.w) {
        Eva::EmVector offset = m_sub1bf0.m_offset20;
        const MobVec4* targetDir = target != nullptr ? &target->m_dir1cd0 : nullptr;
        const Eva::EmVector* goalDir = goal != nullptr ? &m_sub1bf0.m_dira0 : nullptr;
        if ((param->m_flags02 & 0x10) != 0) {
            offset = MobPathOffset(offset, MobPathWay(m_sub1bf0.m_dest60 - GetCenterInline(), targetDir, goalDir));
        } else {
            offset = MobPathOffset(offset, MobPathWay(m_sub1bf0.m_velocity90, targetDir, goalDir));
        }
        m_sub1bf0.m_end40 = m_sub1bf0.m_end40 + offset;
    }
    if (param->m_kind00 == 0) {
        Eva::EmVector start = m_sub1bf0.m_start30;
        Eva::EmVector way = m_sub1bf0.m_end40 - start;
        Eva::EmVector control = Eva::EmMathConst::vW;
        Eva::EmMatrix turn = Eva::EmMathConst::mIdentity;
        MobRotateY(&turn, &turn, 0.34202015f, 0.9396926f);
        control = ::MobTransform(way, turn) * 1.1f + start;
        if (MobSweepPoint(&start, &control, 0x1f) != 0) {
            turn = Eva::EmMathConst::mIdentity;
            MobRotateY(&turn, &turn, -0.34202015f, 0.9396926f);
            control = ::MobTransform(m_sub1bf0.m_end40 - start, turn) * 1.1f + start;
            MobSweepPoint(&start, &control, 0x1f);
        }
        m_sub1bf0.m_control70 = control;
    } else if (param->m_kind00 == 2) {
        Eva::EmVector start = m_sub1bf0.m_start30;
        const Eva::EmVector& ahead = Eva::EmMathConst::vZ;
        Eva::EmVector way = Eva::EmVector(-ahead.x, -ahead.y, -ahead.z, -ahead.w) * MobLength(m_sub1bf0.m_end40 - start);
        Eva::EmVector control = Eva::EmMathConst::vW;
        Eva::EmMatrix facing = Eva::EmMathConst::mIdentity;
        SetRotationFromAngles(&facing, m_motion1cb0[2], m_motion1cb0[0], m_motion1cb0[4]);
        Eva::EmMatrix turn = Eva::EmMathConst::mIdentity;
        SetRotationXYZ(&turn, 0.2617994f, 0.2617994f, 0.0f);
        control = ::MobTransform(way, MobMultiply(turn, facing)) * 1.1f + start;
        if (MobSweepPoint(&start, &control, 0x1f) != 0) {
            SetRotationXYZ(&turn, 0.2617994f, 0.2617994f, 0.0f);
            control = ::MobTransform(way, MobMultiply(turn, facing)) * 1.1f + start;
            MobSweepPoint(&start, &control, 0x1f);
        }
        m_sub1bf0.m_control70 = control;
    }
}

// 0x1400deff0: adds to the level of a skill, which stays at 0 or more; GUESS: name.
void Mob::AddSkillLevel(int id, int kind, int amount) {
    m_list6678.Func0C0110(&id)->Func0C0070(&kind) += amount;
    if (m_list6678.Func0C0110(&id)->Func0C0070(&kind) < 0) {
        m_list6678.Func0C0110(&id)->Func0C0070(&kind) = 0;
    }
}

// 0x1400ea1b0: in state 0x41, places the fighter against the one it holds and turns it there.
void Mob::Func0EA1B0() {
    if (m_sub11d0.m_state3f0 != 0x41) {
        m_flags70 &= ~0x40u;
        m_value271c = 0;
        return;
    }
    if (static_cast<unsigned int>(m_sub1fd0.m_target_mode164) > 1) {
        return;
    }
    Mob* target = m_sub1fd0.m_target050;
    if (target == nullptr) {
        return;
    }
    if (m_value271c == 0 && static_cast<unsigned int>(m_sub11d0.m_bacId0b8 - 0xd7) <= 1) {
        Eva::EmVector own = Eva::EmMathConst::vW;
        Eva::EmVector ownFoot = Eva::EmMathConst::vW;
        Eva::EmVector other = Eva::EmMathConst::vW;
        Eva::EmVector otherFoot = Eva::EmMathConst::vW;
        if (target != nullptr) {
            m_body4d8->vf66(&own, 0);
            m_body4d8->vf66(&ownFoot, 1);
            target->m_body4d8->vf66(&other, 0);
            target->m_body4d8->vf66(&otherFoot, 1);
            Eva::EmVector way = own - other;
            way.y = 0.0f;
            way.w = 0.0f;
            MobNormalizeFlat(&way);
            Eva::EmVector pos = (own + other) / 2.0f + way * 0.65f;
            pos.y = ownFoot.y > otherFoot.y ? ownFoot.y : otherFoot.y;
            pos = pos + (own - ownFoot);
            pos.w = 1.0f;
            if (m_owned4e0 != nullptr) {
                Eva::EmVector from = m_snapshot400.m_pos00;
                Eva::EmVector to(pos.x, pos.y, pos.z, 1.0f);
                Eva::EmVector normal = Eva::EmMathConst::vW;
                float share = 0.0f;
                if (MobBodyCastRay(m_owned4e0->GetBody(), &from, &to, 0x1f, nullptr, &normal, &share) != 0) {
                    pos = (to - from) * (share * 0.9f) + from;
                }
            }
            SetPos(&pos, 0);
            SetPitch(0.0f, 0);
            m_value271c = 1;
        }
    }
    Eva::EmVector dir = target->m_pos1a70 - m_pos1a70;
    dir.y = 0.0f;
    MobNormalizeFlat(&dir);
    if (m_sub11d0.m_bacId0b8 == 0xd8) {
        dir = Eva::EmVector(-dir.x, -dir.y, -dir.z, -dir.w);
    }
    SetDirInline(&dir, 1);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

// 0x1400c0250: adds the shape of one physics body.
void MobBodyVolumes::Add(void* world, const unsigned int* id, int priority) {
    // Views of the physics world (GUESS: names).
    struct Body {
        unsigned char m_pad00[0x44];
        unsigned char m_flags44;
        unsigned char m_pad45[0x2b];
        unsigned int m_id70;
        unsigned char m_pad74[0x04];
        int m_shape78;
        unsigned char m_pad7c[0x34];
    };
    struct World {
        unsigned char m_pad00[0x20];
        Body* m_bodies20;
        unsigned int m_count28;
        const Body& GetBody(unsigned int index) const { return m_bodies20[index]; }
    };
    const World* bodies = static_cast<const World*>(world);
    unsigned int index = *id & 0xffffff;
    if (index == 0xffffff || index >= bodies->m_count28 || (bodies->GetBody(index).m_flags44 & 3) == 0 ||
        bodies->GetBody(index).m_id70 != *id) {
        return;
    }
    if (bodies->GetBody(*id & 0xffffff).m_shape78 + 1 == 0) {
        return;
    }
    XG::Game::Battle::HitAttackVolume volume;
    volume.m_isShotDC = 0;
    m_ids->FillVolume(&volume);
    XG::Game::Battle::Hit::BuildShapeFromBodyId(&volume.m_shape00, *id);
    volume.m_priority70 = priority;
    (*m_hit)->AddAttack(volume, 0);
}

__forceinline int MobLockerSearch::Aims(XG::Game::Battle::Mob* mob) {
    XG::Game::Battle::Mob** self = m_self08;
    MobBattleSys* sys = g_mob_battle_sys;
    if (MobIsInBattle(mob) == 0 || mob->m_index44 == (*self)->m_index44) {
        return 0;
    }
    if (MobFunc120BD0(*self) != 0 && (*self)->m_sub_a10.m_mob10 != mob && (*self)->m_sub_a10.m_mob20 != mob) {
        return 0;
    }
    if (MobFunc1205D0(*self) != 0 && (*self)->m_sub_b10.Func107470() != mob && (*self)->m_sub_b10.Func1074E0() != mob) {
        return 0;
    }
    if (sys->Func156480(mob->m_index44, (*self)->m_index44) != 0) {
        return 0;
    }
    XG::Game::Battle::Mob* aimed = *self;
    if (mob->m_sub1fd0.m_value230 == 1) {
        int id = mob->m_sub1fd0.m_id234;
        if (id < 0 || (aimed != nullptr && aimed->m_index44 == id)) {
            return 1;
        }
    }
    return mob->IsLockedOn(aimed) != 0 || aimed->IsLockedOn(mob) != 0;
}

// 0x1400c0510
XG::Game::Battle::Mob* MobLockerSearch::Find() {
    using XG::Game::Battle::Mob;
    Mob* best = nullptr;
    float nearest = FLT_MAX;
    for (int i = 0; i < 14; ++i) {
        Mob* mob = MobGetByIndex(i);
        if (mob == nullptr || !Aims(mob)) {
            continue;
        }
        Mob* aimer = m_self;
        if (aimer->m_sub1fd0.m_value230 != 3 || (aimer->m_sub1fd0.m_id234 >= 0 && mob->m_index44 != aimer->m_sub1fd0.m_id234)) {
            aimer = mob;
        }
        int index = aimer->m_index44;
        if (index < 0 || static_cast<unsigned int>(index) >= 14 || mob->vf62() != 0) {
            continue;
        }
        auto& slot = m_self->m_sub1fd0.m_slots240[index];
        if (slot.m_lo == 0) {
            slot.m_lo = 1;
            slot.m_hi = aimer->m_sub1fd0.m_time23c;
            slot.m_id = i;
        }
        XG::Eva::EmVector way = mob->m_pos1a70 - m_self->m_pos1a70;
        float distance = std::sqrt(way.x * way.x + way.y * way.y + way.z * way.z);
        if (nearest > distance) {
            nearest = distance;
            best = mob;
        }
    }
    return best;
}

// The functions the portrait manager calls to draw a fighter in a cell of the HUD.
struct MobPortraitShadows {
    void SetParam(const XG::Game::Common::ShadowParam& param);  // sub_1402d4fa0
    void Update();                                              // sub_1402d5190
};
extern MobPortraitShadows* g_mob_portrait_shadows;  // dat_141568248

// The face motions a portrait plays (GUESS: names). A vector of records of 0x70 bytes.
struct MobPortraitFace {
    MobPortraitFace() { std::memset(this, 0, sizeof(*this)); }
    ~MobPortraitFace();  // sub_14022dae0
    void Apply(XG::Game::Battle::Mob* mob, XG::Eva::EmMatrix* view, XG::Eva::EmMatrix* projection, int arg4, void* arg5);  // sub_14022dc70

    void* m_begin00;
    void* m_end08;
    void* m_capacity10;
};

struct MobPortraitFaceTable {
    void Get(MobPortraitFace* out, int kind, XG::Game::Battle::Mob* mob);  // sub_14022ec40
};
extern MobPortraitFaceTable* g_mob_portrait_faces;  // dat_14157f978

void InvertMatrix(XG::Eva::EmMatrix* out, const XG::Eva::EmMatrix* matrix);  // sub_140096320

struct MobPortraitAccess {
    static void Prepare(XG::Game::Battle::Mob* mob, XG::Game::Common::PortraitRenderingSetupParam& param);
    static void Finish(XG::Game::Battle::Mob* mob, XG::Game::Common::PortraitRenderingSetupParam& param);
    static XG::Game::Battle::MobBody* GetBody(XG::Game::Battle::Mob* mob) { return mob->m_body4d8; }
};

static __forceinline __m128 MobPortraitRow(const __m128& row, const XG::Eva::EmMatrix& m) {
    __m128 w = _mm_mul_ps(m.r[3], _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(row, row, 0xff))));
    __m128 z = _mm_mul_ps(m.r[2], _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(row, row, 0xaa))));
    __m128 y = _mm_mul_ps(m.r[1], _mm_set1_ps(_mm_cvtss_f32(_mm_shuffle_ps(row, row, 0x55))));
    __m128 x = _mm_mul_ps(m.r[0], _mm_set1_ps(_mm_cvtss_f32(row)));
    return _mm_add_ps(_mm_add_ps(x, y), _mm_add_ps(z, w));
}

static __forceinline XG::Eva::EmMatrix MobPortraitMultiply(const XG::Eva::EmMatrix& a, const XG::Eva::EmMatrix& b) {
    XG::Eva::EmMatrix out;
    out.r[0] = MobPortraitRow(a.r[0], b);
    out.r[1] = MobPortraitRow(a.r[1], b);
    out.r[2] = MobPortraitRow(a.r[2], b);
    out.r[3] = MobPortraitRow(a.r[3], b);
    return out;
}

// 0x1400e4010
void MobPortraitDrawColor(void* mob, XG::Eva::EmDrawContext* context) {
    if (mob == nullptr) {
        return;
    }
    if (XG::Game::Battle::MobBody* body = MobPortraitAccess::GetBody(static_cast<XG::Game::Battle::Mob*>(mob))) {
        body->vf09(context);
    }
}

// 0x1400e4030
void MobPortraitDrawNormal(void* mob, XG::Eva::EmDrawContext* context) {
    if (mob == nullptr) {
        return;
    }
    if (XG::Game::Battle::MobBody* body = MobPortraitAccess::GetBody(static_cast<XG::Game::Battle::Mob*>(mob))) {
        body->vf13(context);
    }
}

// 0x1400e4050: reads the two light vectors and the world matrix of the body. c is a matrix.
void MobPortraitGetLight(void* mob, XG::Eva::EmVector& a, XG::Eva::EmVector& b, XG::Eva::EmVector& c) {
    if (mob == nullptr) {
        return;
    }
    if (XG::Game::Battle::MobBody* body = MobPortraitAccess::GetBody(static_cast<XG::Game::Battle::Mob*>(mob))) {
        a = *body->vf76();
        b = *body->vf78();
        reinterpret_cast<XG::Eva::EmMatrix&>(c) = *body->vf140();
    }
}

// 0x1400e40f0: puts back what the preparation saved.
void MobPortraitFinish(void* mob, XG::Game::Common::PortraitRenderingSetupParam& param) {
    if (mob != nullptr) {
        MobPortraitAccess::Finish(static_cast<XG::Game::Battle::Mob*>(mob), param);
    }
}

__forceinline void MobPortraitAccess::Finish(XG::Game::Battle::Mob* mob, XG::Game::Common::PortraitRenderingSetupParam& param) {
    mob->SetPitch(param.unk20.x, 0);
    mob->m_value1ce0 = param.unk20.y;
    mob->m_bodyOffset1b10 = param.unk30;
    mob->PlayAction(param.unk00);
}

// 0x1400e4140: saves the fighter's action and pose, then puts the face motion of the
// portrait on it and moves the body in front of the portrait's camera.
void MobPortraitPrepare(void* mob, XG::Game::Common::PortraitRenderingSetupParam& param) {
    if (mob != nullptr) {
        MobPortraitAccess::Prepare(static_cast<XG::Game::Battle::Mob*>(mob), param);
    }
}

__forceinline void MobPortraitAccess::Prepare(XG::Game::Battle::Mob* mob, XG::Game::Common::PortraitRenderingSetupParam& param) {
    using namespace XG;
    mob->m_sub6430.m_value0e0 = 1;
    MobPortraitCameras* cameras = reinterpret_cast<MobPortraitCameras*>(g_mob_mode_gate);
    Game::Common::Scene* scene = Game::Common::Scene::GetInstancePtr();
    MobPortraitShadows* shadows = g_mob_portrait_shadows;
    Game::Common::ShadowParam shadow;
    scene->GetShadowParam(shadow);
    scene->SetMainCamera(cameras->GetMainCamera());
    shadows->SetParam(shadow);
    shadows->Update();

    param.unk00 = mob->m_sub11d0.m_bacId0b8;
    param.unk04 = mob->m_sub11d0.m_value0d0;
    param.unk10 = mob->m_pos1a70;
    param.unk20.x = mob->m_motion1cb0[3];
    param.unk20.y = mob->m_value1ce0;
    param.unk30 = mob->m_bodyOffset1b10;

    MobPortraitFace face;
    int kind;
    if (param.type == 1) {
        kind = 1;
    } else if (param.type == 0) {
        kind = 0;
    } else {
        kind = 2;
    }
    g_mob_portrait_faces->Get(&face, kind, mob);
    Eva::EmMatrix view = param.view;
    face.Apply(mob, &param.view, &param.projection, 1, nullptr);

    Game::Battle::MobBody* body = mob->m_body4d8;
    Eva::EmVector target = view.Row(3);
    Eva::EmVector size = body->vf70(0);
    float distance = 1.0f;
    if (body->vf30() == 0x69) {
        if (size.z > 1.0f) {
            distance = (size.z - 1.0f) * 0.7f + 1.0f;
        } else {
            distance = 1.0f;
        }
        if (size.z < 1.0f) {
            param.translate = Eva::EmVector(0.0f, -0.015f, 0.0f, 0.0f);
            param.lerp = -0.28f;
        }
    }
    if (param.type == 2 && (body->vf30() == 0x65 || body->vf30() == 0x67)) {
        if (size.z > 1.0f) {
            param.translate = Eva::EmVector(0.0f, -0.023f, -0.111f, 0.0f);
        } else {
            param.translate = Eva::EmVector(0.0f, -0.027f, -0.056f, 0.0f);
        }
    }
    if (body->vf30() == 0x68 && size.z < 1.0f) {
        param.translate = Eva::EmVector(0.0f, -0.008f, 0.0f, 0.0f);
        param.lerp = 0.156f;
    }
    if (body->vf30() == 0x6b) {
        param.keep_dfd = 1;
    }
    float depth = target.z - (distance - size.z);

    // Turn the body about its raised origin so that it faces the camera the same way.
    Eva::EmMatrix world = *body->vf140();
    Eva::EmVector raise;
    raise.x = 0.0f;
    float height = body->vf101();
    raise.y = height;
    raise.z = 0.0f;
    raise.w = 0.0f;
    world.Row(3) = world.Row(3) + raise;
    Eva::EmMatrix inverse = view;
    InvertMatrix(&inverse, &inverse);
    Eva::EmMatrix lower = Eva::EmMathConst::mIdentity;
    for (int i = 0; i < 4; ++i) {
        float w = lower.m[i][3];
        lower.m[i][0] += w * 0.0f;
        lower.m[i][1] += w * height;
        lower.m[i][2] += w * 0.0f;
    }
    InvertMatrix(&lower, &lower);
    Eva::EmMatrix moved = world;
    Eva::EmMatrix turned = MobPortraitMultiply(MobPortraitMultiply(*Game::Battle::PostMultiplyMatrix(&moved, &param.view), inverse), lower);
    body->vf139(&turned);
    body->vf01(0.0f, 0);

    param.view = view;
    param.view_target.r[0] = view.r[0];
    param.view_target.r[1] = view.r[1];
    param.view_target.r[2] = view.r[2];
    target.z = depth;
    param.view_target.Row(3) = target;
}

// 0x1400e4a50: the other way round. c is a matrix.
void MobPortraitSetLight(void* mob, const XG::Eva::EmVector& a, const XG::Eva::EmVector& b, XG::Eva::EmVector& c) {
    if (mob == nullptr) {
        return;
    }
    if (XG::Game::Battle::MobBody* body = MobPortraitAccess::GetBody(static_cast<XG::Game::Battle::Mob*>(mob))) {
        body->vf75(&a);
        body->vf77(&b);
        body->vf139(reinterpret_cast<const XG::Eva::EmMatrix*>(&c));
    }
}

// 0x1400e2f20: character files of a player for one of its forms, or null.
XG::Game::Battle::MobCharacterFiles* MobBattleSys::GetFormFiles(int index, int which) {
    if (static_cast<unsigned int>(index) >= 14) {
        return nullptr;
    }
    std::map<int, XG::Game::Battle::MobCharacterFiles*>& sets = GetFileSets(index);
    std::map<int, XG::Game::Battle::MobCharacterFiles*>::iterator found = sets.find(which);
    if (found == sets.end()) {
        return nullptr;
    }
    return found->second;
}

// 0x1400e1130: turns 16-bit floats into 32-bit ones.
void MobHalvesToFloats(float* out, const unsigned short* in, int count) {
    for (unsigned int i = 0; i < static_cast<unsigned int>(count); ++i) {
        unsigned int half = *in++;
        union {
            unsigned int bits;
            float value;
        };
        if ((half & 0x7fff) == 0) {
            bits = half << 16;
        } else {
            unsigned int exponent = (half >> 10) & 0x1f;
            exponent += 0x70;
            bits = ((((half & 0xffff8000) << 3) | (half & 0x3ff)) << 13) | (exponent << 23);
        }
        *out++ = value;
    }
}

// 0x1400d0e90
int MobIsZero(const XG::Eva::EmVector* v) {
    const XG::Eva::EmVector& zero = XG::Eva::EmMathConst::vZero;
    return v->x == zero.x && v->y == zero.y && v->z == zero.z && v->w == zero.w ? 1 : 0;
}

// 0x1400c82a0: the hit table with an id in a BDM file.
const XG::Game::Battle::MobHitTable* MobFindHitTable(const void* file, int id) {
    struct Header {
        int m_magic00;
        int m_unk04;
        int m_count08;
        unsigned int m_offset0c;
    };
    struct Table {
        int m_id00;
        unsigned char m_pad04[0x500];
    };
    const Header* header = static_cast<const Header*>(file);
    int count = header->m_count08;
    if (count <= 0 || header->m_offset0c < 0x10) {
        return nullptr;
    }
    const Table* tables = reinterpret_cast<const Table*>(reinterpret_cast<const unsigned char*>(header) + header->m_offset0c);
    if (tables == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < count; ++i) {
        if (id == tables[i].m_id00) {
            return reinterpret_cast<const XG::Game::Battle::MobHitTable*>(&tables[i]);
        }
    }
    return nullptr;
}

// 0x1400c90d0: health in percent, from the values as the network sends them.
float MobFunc0C90D0(const XG::Game::Battle::MobStatsB0* stats) {
    if (stats->m_factor054 <= 0.0f) {
        return 0.0f;
    }
    float maximum = HalfToFloat(static_cast<unsigned short>(FloatToHalf(stats->m_factor054)));
    return HalfToFloat(static_cast<unsigned short>(FloatToHalf(stats->m_value50))) / maximum * 100.0f;
}

// 0x1400c97e0: the level of a skill that AddSkillLevel counts, 0 for one that is not there.
int MobGetSkillLevel(XG::Game::Battle::Mob* mob, int id, int kind) {
    typedef std::map<int, int> Levels;
    const std::map<int, Levels>& skills = mob->GetSkillLevels();
    for (std::map<int, Levels>::const_iterator skill = skills.begin(); skill != skills.end(); ++skill) {
        if (skill->first == id) {
            for (Levels::const_iterator level = skill->second.begin(); level != skill->second.end(); ++level) {
                if (level->first == kind) {
                    return level->second;
                }
            }
            return 0;
        }
    }
    return 0;
}

inline float MobRound(float value) {
    return static_cast<float>(static_cast<int>(value >= 0.0f ? value + 0.5f : value - 0.49999994f));
}

// 0x1400e1310: an angle in radians as 16 bits for a whole turn.
short MobAngleToShort(float angle) {
    return static_cast<short>(static_cast<int>(MobRound(angle * 10430.378f)));
}
