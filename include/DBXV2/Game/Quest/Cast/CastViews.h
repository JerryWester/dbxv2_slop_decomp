#pragma once
// Views of the services the quest casts use, shared by the Cast units.
#include <string>
#include <vector>
#include "Game/Quest/Cast/EventCast.h"

namespace XG {
namespace Game {
namespace Battle {
class AllstarBuffSetting;
class MobBody;
}  // namespace Battle
namespace Lobby {
struct LobbyCharaEntry;
struct LobbyCharaTable;
}  // namespace Lobby
namespace Quest {
class EventDemo;
class QuestObjectManager;
struct EventMobRecord;

int IsRaidBossScaled();  // sub_140818bf0
int GetPlayerCount();    // 0x140815fa0

namespace Cast {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.

// The quest script's flow (+0x930 of the quest system).
struct CastFlow {
    int GetLeader();             // sub_140805e60
    int GetLeaderSide();         // sub_140805e90
    int HasFlag(int flag, int team);  // sub_140805de0 (GUESS: name)
    int IsActive();              // sub_1408064f0
    int IsOffline();             // sub_140806580
    int IsReady(int flag, int wait);  // sub_1408066b0
};

// The quest's cast list (+0x960 of the quest system).
struct CastList {
    int GetCastCount();                  // sub_1407e35b0
    EventCast* GetCast(int index);       // sub_1407e3530
    EventCast* GetHost();                // sub_1407e3290 (GUESS: name)
    void Release(EventCast* cast);       // sub_1407e3f20 (GUESS: name)
    void Spawn(EventCast* cast, int arg, int action);  // sub_1407e3e50 (GUESS: name)
    int GetCount();                      // sub_1407e2eb0
    EventCast* Get(int index);           // sub_1407e2e30
    EventCast* GetBySide(int side);      // sub_1407e3460
    int HasTeam(int team);               // sub_1407e36f0
    void Register(CastSetup* setup, int team, int id);  // sub_1407e3980
};

// The quest's cast observers (+0x968 and the current mode at +0xa00).
struct CastObserver {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void OnSetup(CastSetup* setup, EventCast* cast) = 0;  // [3]
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void OnValue(EventCast* cast, int value, float time, int extra) = 0;  // [7]
    virtual void On49(EventCast* cast) = 0;  // [8]
    virtual void On48(EventCast* cast) = 0;  // [9]
    virtual void On45(EventCast* cast) = 0;  // [10]
    virtual void On47(EventCast* cast) = 0;  // [11]
    virtual void On51(EventCast* cast) = 0;  // [12]
    virtual void On52(EventCast* cast) = 0;  // [13]
};
struct CastMode {
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void OnSetup(CastSetup* setup, EventCast* cast) = 0;  // [3]
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void OnValue(EventCast* cast, int value, float time, int extra) = 0;  // [8]
    virtual void On49(EventCast* cast) = 0;  // [9]
    virtual void On48(EventCast* cast) = 0;  // [10]
    virtual void On45(EventCast* cast) = 0;  // [11]
    virtual void On47(EventCast* cast) = 0;  // [12]
    virtual void On51(EventCast* cast) = 0;  // [13]
    virtual void On52(EventCast* cast) = 0;  // [14]
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual int GetMode() = 0;  // [18] +0x90
};

// The character voice player (+0x940 of the quest system).
struct CastVoice {
    void Play(int chara, int costume, int voice, int kind);  // sub_1407b9010
};
struct CastVoiceOwner {
    CastVoice* GetVoice();  // shared_vfunc_140022660
    unsigned char m_unknown00[0x7c];
    int m_enabled7c;
};

struct CastLocator {
    // GUESS: returns the location record of a player's spawn point.
    std::string GetLocation(int player, int target);  // sub_140801ed0
};
struct CastRecords {
    EventMobRecord* Find(const CastData* data);  // sub_140809680
};
struct CastPlayerInfo {
    unsigned char m_unknown00[0x74];
    unsigned short m_type74;
};
struct CastSubDemo;
int sub_14081e530(CastSubDemo* demo);
int sub_14081e540(CastSubDemo* demo);
int sub_140771dd0(void* demo);
struct CastAllstarOwner {
    Battle::AllstarBuffSetting* GetBuffSetting();  // shared_vfunc_1402510F0
};

struct CastVfxOwner {
    void* m_vtable00;
    Battle::MobBody* m_body08;
};
struct CastGbbWatcher {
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
    virtual int vf20(int index) = 0;  // +0xa0
    virtual int vf21(int index) = 0;  // +0xa8
};

// The quest system (dat_1415681b8).
struct CastQuestSystem {
    float GetLifeMax();                             // sub_14080e3a0
    CastPlayerInfo* GetPlayerInfo(int index);       // sub_14080e3d0
    void ReleaseTeam(int team);                     // sub_14080d250
    int FindSideByChara(int chara);                 // sub_14080dba0
    void SetTeam(int id, int team);                 // sub_140810aa0
    void OnAreaChange(EventCast* cast, int master, int old);  // sub_140812b20
    __int64 GetTeamValue(int id);                     // sub_14080e4d0
    void RegisterEntry(Lobby::LobbyCharaEntry* entry, int team);  // sub_140810b50
    int IsHostSide();                               // sub_1400d0370
    int IsWatching();                               // sub_140155da0 (GUESS: name)
    int GetSlotChara(int slot);                     // sub_14080e810 (GUESS: name)
    int GetSlotValue(int slot);                     // sub_14080e7e0 (GUESS: name)
    int GetArea();                                  // sub_14080e240 (GUESS: name)
    unsigned int GetRandom(unsigned int slot);      // sub_14080e7b0 (GUESS: name)
    int FindPartner(int index);                     // sub_140812760 (GUESS: name)
    int GetKind() { return m_value_a0 >= 0x13 ? 0x12 : m_value_a0; }
    int GetHostIndex() {
        if (m_casts960 != nullptr) {
            EventCast* cast = m_casts960->GetHost();
            if (cast != nullptr) {
                return cast->GetPlayerIndex();
            }
        }
        return -1;
    }
    EventCast* GetCastAt(int index) {
        if (m_casts960 != nullptr && index >= 0 && index < m_casts960->GetCount()) {
            return m_casts960->Get(index);
        }
        return nullptr;
    }
    int IsAllstarMode() {
        return m_mode_a00 != nullptr && m_mode_a00->GetMode() == 7;
    }
    Battle::AllstarBuffSetting* GetAllstarBuffSetting() {
        if (IsAllstarMode()) {
            return m_allstar_a20->GetBuffSetting();
        }
        return nullptr;
    }

    unsigned char m_unknown000[0xa0];
    int m_value_a0;
    int m_value_a4;
    unsigned char m_unknown0a8[0xac - 0xa8];
    int m_seed_ac;  // GUESS: seed of the random fighter pick
    unsigned char m_unknown0b0[0x3e4 - 0xb0];
    int m_value3e4;  // the last cast a mob attached to (GUESS)
    unsigned char m_unknown3e8[0x448 - 0x3e8];
    int m_chara448;
    unsigned char m_unknown44c[0x908 - 0x44c];
    void* m_demo908;
    EventDemo* m_demo910;
    QuestObjectManager* m_objects918;
    CastLocator* m_locator920;
    CastRecords* m_records928;
    CastFlow* m_flow930;
    unsigned char m_unknown938[0x940 - 0x938];
    CastVoiceOwner* m_voice940;
    unsigned char m_unknown948[0x958 - 0x948];
    CastVfxOwner* m_vfx958;
    CastList* m_casts960;
    CastObserver* m_observer968;
    unsigned char m_unknown970[0xa00 - 0x970];
    CastMode* m_mode_a00;
    CastGbbWatcher* m_watcher_a08;
    CastSubDemo* m_demoa10;
    unsigned char m_unknowna18[0x08];
    CastAllstarOwner* m_allstar_a20;
};
extern CastQuestSystem* g_1415681b8;

struct CastGate {
    const char* m_name00;
};
struct CastGates;
CastGate* xv2p_StageGtFindGate(CastGates* gates, int code, int value);  // sub_14014af70

struct CastGbbMap {
    void* FindLocation(const char* name, Eva::EmVector* pos, Eva::EmVector* dir);  // sub_1401a1dc0
    int Func1A27C0(int index);  // sub_1401a27c0
    int Func1A1530(int index);  // sub_1401a1530
};

// The battle's player slots (+0x7c). GUESS: names.
struct CastSlots {
    int GetLocal();  // nt_training_qol_140092050
};

// The battle field's map (+0x1b160 of the field). GUESS: names.
struct CastFieldMap {
    int IsReached(int index);  // sub_1401c75c0
    int IsNear(int index);     // sub_1401c75e0
};
struct CastScriptMgr {
    int GetMode();             // sub_140181aa0
    void SetMode(int mode);    // sub_140183fe0
};
struct CastField {
    unsigned char m_unknown00000[0x1b160];
    CastFieldMap m_map1b160;
};

// The battle system (dat_1415681c0).
struct CastBattle {
    int IsGbb();  // sub_140155f70
    int IsGbbMode();  // xv2p_ProtectIsGbbMode
    int IsPaused();  // sub_140156360 (GUESS: name)
    void SetTeamMode(int team, int mode);  // sub_140157d90 (GUESS: name)
    int GetTeamSlot(int team);             // sub_140155020 (GUESS: name)
    int Func156480(int a, int b);          // sub_140156480
    CastGbbMap* GetGbbMap() { return reinterpret_cast<CastGbbMap*>(m_unknown0000 + 0xd5e0); }
    CastSlots* GetSlots() { return reinterpret_cast<CastSlots*>(m_unknown0000 + 0x7c); }
    CastSetup* GetSetup(int team) {
        return reinterpret_cast<CastSetup*>(m_unknown0000 + 0xe0) + team;
    }
    Battle::Mob* GetPlayerAt(int index) {
        if (static_cast<unsigned int>(index) < 14) {
            return m_players3a58[index];
        }
        return nullptr;
    }
    Battle::Mob* GetPlayer(int index) {
        Battle::Mob* mob = nullptr;
        if (index >= 0 && index < GetPlayerCount() && static_cast<unsigned int>(index) < 14) {
            mob = m_players3a58[index];
        }
        return mob;
    }

    unsigned char m_unknown0000[0x3a58];
    Battle::Mob* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    CastField* m_field4a58;
    unsigned char m_unknown4a60[0x4a80 - 0x4a60];
    CastScriptMgr* m_mgr4a80;
    unsigned char m_unknown4a88[0x6f20 - 0x4a88];
    int m_local6f20;
    unsigned char m_unknown6f24[0x6f38 - 0x6f24];
    unsigned char m_gates6f38[8];
};
extern CastBattle* g_1415681c0;
extern void* g_1415827e8;

// The stage list (dat_141587a58).
struct CastStageEntry {
    unsigned char m_unknown00[0x28];
    std::string m_name28;
};
struct CastStage {
    CastStageEntry* GetEntry(int index);  // sub_140345d00
    unsigned char m_unknown000[0x270];
    std::vector<void*> m_entries270;
};
extern std::vector<CastStage*> g_141587a58;

// GUESS: looks a location up in a stage's locator list.
void* sub_140279a10(const char* name, void* map, Eva::EmVector* pos, Eva::EmVector* dir);

struct CastNameTable {
    const wchar_t* GetName(int chara, int costume);  // sub_140678360
};
struct CastMenu {
    CastNameTable* GetNames();  // sub_140668cb0
};
extern CastMenu* g_1415681d0;

struct CastNet {
    void Send(int target, unsigned short code, int team, short kind, char mode);  // sub_140201e40
};
extern CastNet* g_14157f968;

struct CastRefresher {
    void Refresh(int player);  // sub_140064200
    void Add(Battle::Mob* mob);  // sub_140064150
    void Func069D00(int player, void* stats, int flag, int parts);  // sub_140069d00
    void Func0653C0(Battle::Mob* mob, int a, int b, int c);         // sub_1400653c0
};
CastRefresher* sub_140064940();

// The character table views the setup uses.
struct CastBlastRecord {
    unsigned char m_unknown00[0x08];
    short m_skills08[7];
};
struct CastCharaRecord {
    unsigned char m_unknown00[0x18];
    short m_parts18;
};
struct CastFiles {
    const void* GetData(int index);  // 0x140113d60
};
extern CastFiles* g_141568238;
CastBlastRecord* nt_ki_blast_type_1402C5870(const void* table, int chara, int costume, int level);
CastCharaRecord* sub_1402c5560(const void* table, int chara);
struct CastResources {
    int GetParts(int chara, int costume);  // sub_140295770
    void Load(CastSetup* setup, float* hp, float* ki, float* stamina, void* party, int alternate,
              bool online, int index);  // sub_140294ba0
    void Func295890(void* stats, CastSetup* setup, void* slots, int flag40, bool online,
                    int hasGbb, int slotVal);  // sub_140295890
};
extern CastResources* g_141568318;
struct CastSession {
    bool IsOnline();  // sub_140850b50
    int GetProgress();  // sub_1408506c0 (GUESS: name)
};
struct CastSessionOwner {
    CastSession* GetSession();  // sub_140828ce0
};
extern CastSessionOwner* g_141568310;
extern Lobby::LobbyCharaTable* g_141568240;
struct CastLobbyTable {
    void Get(Lobby::LobbyCharaEntry* entry, int team);  // sub_14027a150
};
void sub_1404c0f90(int value, CastSetup* setup, Lobby::LobbyCharaEntry* entry);

// The quest character record of a spec (GetQuestChara).
struct CastQuestChara {
    int m_chara00;
    int m_value04;
    unsigned char m_unknown08[0x20 - 0x08];
    short m_value20;
    short m_parts22;
    int m_value24;
    short m_stats28[5];
    unsigned char m_unknown32[0x60 - 0x32];
    short m_skills60[9];
    unsigned char m_unknown72[0x74 - 0x72];
    unsigned short m_type74;
    short m_parts76;
    short m_parts78;
    short m_parts7a;
    short m_unknown7c;
    short m_parts7e;
    short m_unknown80;
    short m_parts82;
    short m_unknown84;
    short m_parts86;
    unsigned char m_unknown88[0x94 - 0x88];
    short m_skills94[9];
};

int sub_140816b70();  // the local player's chara code
int sub_140818590();  // nonzero while the quest is online
int sub_140815700();
int sub_140815ea0();
int sub_140817550();
int sub_140818ac0();
int sub_140816dd0(int chara, int costume);
int sub_14080aae0(const char* code);
int sub_140092930(void* party, int index);
void sub_140092430(CastSetup* setup);  // QuestPlayerSetup::Init

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
