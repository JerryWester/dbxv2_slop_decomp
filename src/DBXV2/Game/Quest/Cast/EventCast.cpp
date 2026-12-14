// XG::Game::Quest::Cast::EventCast
#include "Game/Quest/Cast/EventCast.h"

#include <string.h>

#include "XG/Heap.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/Quest/Attach/AttachAllProducation.h"
#include "Game/Quest/Attach/AttachHypno.h"
#include "Game/Quest/Attach/AttachMaster.h"
#include "Game/Quest/Attach/AttachOdekake.h"
#include "Game/Quest/Attach/AttachPowerUp.h"
#include "Game/Quest/Attach/AttachRegenerate.h"
#include "Game/Quest/EventDemo.h"
#include "Game/Quest/QSTResourceManager.h"

namespace XG {
namespace Game {
namespace Quest {

int IsRaidBossScaled();  // sub_140818bf0
int GetPlayerCount();    // 0x140815fa0

namespace Cast {

// Borrowed views of external services; only the accessed members are typed.
// GUESS: names.

// The quest script's flow (+0x930 of the quest system).
struct CastFlow {
    int GetLeader();             // sub_140805e60
    int GetLeaderSide();         // sub_140805e90
    int IsActive();              // sub_1408064f0
    int IsOffline();             // sub_140806580
    int IsReady(int flag, int wait);  // sub_1408066b0
};

// The quest's cast list (+0x960 of the quest system).
struct CastList {
    int GetCastCount();                  // sub_1407e35b0
    EventCast* GetCast(int index);       // sub_1407e3530
    int GetCount();                      // sub_1407e2eb0
    EventCast* Get(int index);           // sub_1407e2e30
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
int sub_140771dd0(void* demo);

// The quest system (dat_1415681b8).
struct CastQuestSystem {
    float GetLifeMax();                             // sub_14080e3a0
    CastPlayerInfo* GetPlayerInfo(int index);       // sub_14080e3d0
    void ReleaseTeam(int team);                     // sub_14080d250
    void SetTeam(int id, int team);                 // sub_140810aa0
    void* GetTeamValue(int id);                     // sub_14080e4d0
    void RegisterEntry(Lobby::LobbyCharaEntry* entry, int team);  // sub_140810b50
    int IsHostSide();                               // sub_1400d0370
    EventCast* GetCastAt(int index) {
        if (m_casts960 != nullptr && index >= 0 && index < m_casts960->GetCount()) {
            return m_casts960->Get(index);
        }
        return nullptr;
    }

    unsigned char m_unknown000[0x448];
    int m_chara448;
    unsigned char m_unknown44c[0x908 - 0x44c];
    void* m_demo908;
    EventDemo* m_demo910;
    unsigned char m_unknown918[0x920 - 0x918];
    CastLocator* m_locator920;
    CastRecords* m_records928;
    CastFlow* m_flow930;
    unsigned char m_unknown938[0x940 - 0x938];
    CastVoiceOwner* m_voice940;
    unsigned char m_unknown948[0x960 - 0x948];
    CastList* m_casts960;
    CastObserver* m_observer968;
    unsigned char m_unknown970[0xa00 - 0x970];
    CastMode* m_mode_a00;
    unsigned char m_unknowna08[0xa10 - 0xa08];
    CastSubDemo* m_demoa10;
};
extern CastQuestSystem* g_1415681b8;

struct CastGate {
    const char* m_name00;
};
struct CastGates;
CastGate* xv2p_StageGtFindGate(CastGates* gates, int code, int value);  // sub_14014af70

struct CastGbbMap {
    void* FindLocation(const char* name, Eva::EmVector* pos, Eva::EmVector* dir);  // sub_1401a1dc0
};

// The battle system (dat_1415681c0).
struct CastBattle {
    int IsGbb();  // sub_140155f70
    CastGbbMap* GetGbbMap() { return reinterpret_cast<CastGbbMap*>(m_unknown0000 + 0xd5e0); }

    unsigned char m_unknown0000[0x6f20];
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
};
extern CastResources* g_141568318;
struct CastSession {
    bool IsOnline();  // sub_140850b50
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
};

int sub_140816b70();  // the local player's chara code
int sub_140818590();  // nonzero while the quest is online
int sub_140815700();
int sub_140815ea0();
int sub_140816dd0(int chara, int costume);
int sub_14080aae0(const char* code);
int sub_140092930(void* party, int index);
void sub_140092430(CastSetup* setup);  // QuestPlayerSetup::Init

namespace {
// Attachments take the cast as their character view.
inline Attach::AttachChara* AsChara(EventCast* cast) {
    return reinterpret_cast<Attach::AttachChara*>(cast);
}
inline const Attach::AttachParam* AsParam(CastData* data) {
    return reinterpret_cast<const Attach::AttachParam*>(data);
}
inline const Attach::AttachOwner* AsOwner(EventMobSpec* spec) {
    return reinterpret_cast<const Attach::AttachOwner*>(spec);
}
}  // namespace

inline int EventCast::FindGbbLocation(const std::string& name, Eva::EmVector* pos, Eva::EmVector* dir) {
    CastBattle* battle = g_1415681c0;
    if (battle != nullptr && battle->IsGbb()) {
        CastGbbMap* map = battle->GetGbbMap();
        if (map != nullptr && map->FindLocation(name.c_str(), pos, dir) != nullptr) {
            return 1;
        }
    }
    return 0;
}

void CastData::CopyFrom(const CastData* source) {
    if (source != nullptr) {
        m_id00 = source->m_id00;
        m_value0c = source->m_value0c;
        m_chara10 = source->m_chara10;
        m_value14 = source->m_value14;
        m_value18 = source->m_value18;
        m_kind1c = source->m_kind1c;
        m_value20 = source->m_value20;
        m_value24 = source->m_value24;
        m_value28 = source->m_value28;
        m_value2c = source->m_value2c;
        m_value30 = source->m_value30;
        m_flags34 = source->m_flags34;
        m_move38 = source->m_move38;
        for (int i = 0; i < 9; i++) {
            m_subSkills3a[i] = source->m_subSkills3a[i];
        }
    }
}

EventCast::EventCast()
    : m_value20(0),
      m_value24(-1),
      m_value28(-1),
      m_value2c(-1),
      m_value30(-1),
      m_value34(-1),
      m_data38(nullptr),
      m_role2d8(4),
      m_kind2dc(1),
      m_value2e0(-1),
      m_links2e8(nullptr),
      m_side2f0(-1),
      m_level2f4(0),
      m_flagWord2f8(0),
      m_flagWord2fc(0),
      m_attachMask300(0),
      m_flags304(0),
      m_life308(300.0f),
      m_value30c(0.0f),
      m_value310(0.0f),
      m_lifeMax314(300.0f),
      m_value318(300.0f),
      m_value31c(300.0f),
      m_pos320(Eva::EmMathConst::vZero),
      m_value330(0),
      m_value334(0),
      m_value338(0),
      m_value33c(0),
      m_value340(0),
      m_value344(0),
      m_value348(0),
      m_team34c(-1),
      m_value350(-1),
      m_state354(0),
      m_state358(-1),
      m_master35c(-1),
      m_master360(-1),
      m_value364(-1),
      m_value368(-1),
      m_value36c(-1),
      m_value370(-1.0f),
      m_value374(0.0f),
      m_value378(-1.0f),
      m_value37c(0.0f),
      m_owner380(-1),
      m_move384(-1),
      m_value388(0),
      m_value38c(0),
      m_value390(0),
      m_value398(0),
      m_value39c(0),
      m_scale3a0(0.0f),
      m_value3a4(-1),
      m_chara3a8(-1),
      m_value3ac(0),
      m_request3b0(-1),
      m_requestPlayer3b4(-1),
      m_location3b8(""),
      m_timer3d8(0.0f),
      m_timer3dc(0.0f),
      m_flags3e0(0),
      m_value3e4(0.0f),
      m_value3e8(0.0f),
      m_value3ec(0.0f),
      m_value3f0(-1),
      m_value3f4(-1),
      m_value3f8(-1),
      m_skin3fc(-1),
      m_value400(-1),
      m_value404(500),
      m_value408(-1),
      m_value40c(-1),
      m_value410(-1),
      m_value414(-1),
      m_value418(-1),
      m_value41c(-1),
      m_value420(-1),
      m_dirty458(0),
      m_snapLife45c(0.0f),
      m_snapChara460(-1),
      m_snapState464(0),
      m_snapFlags468(0),
      m_snapFlags46c(0) {
    memset(m_attach428, 0, sizeof(m_attach428));
}

inline EventCast::~EventCast() {
    for (int i = 0; i < 6; i++) {
        if (m_attach428[i] != nullptr) {
            delete m_attach428[i];
            m_attach428[i] = nullptr;
        }
    }
}

void EventCast::SendAttach5Event0(int value) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 0, value, -1);
    }
}

void EventCast::vf01() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && (m_flags304 & 0x20)) {
        int leader = quest->m_flow930->GetLeader();
        if (leader >= 0 && leader < GetPlayerCount()) {
            CastPlayerInfo* info = quest->GetPlayerInfo(leader);
            if (info != nullptr) {
                unsigned int type = info->m_type74;
                type = type > 0u ? type : 0u;
                m_spec40.SetType(type < 199u ? type : 199u);
            }
        }
    }
}

void EventCast::vf49() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->On49(this);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->On49(this);
        }
    }
}

void EventCast::ProcessRequest() {
    if (m_requestPlayer3b4 != sub_140816b70()) {
        return;
    }
    switch (m_request3b0) {
    case 0:
        SetGoal(GetCharaCode());
        break;
    case 2:
        vf64();
    case 1:
    case 3:
        SetName(m_location3b8.c_str(), 1);
        break;
    default:
        return;
    }
    JoinAlly();
    switch (m_state354) {
    case 1:
        m_state354 = 0;
        break;
    case 8:
        m_state354 = 7;
        break;
    }
    int value = m_master360;
    int code = GetCharaCode();
    if (g_1415681c0 != nullptr && g_1415827e8 != nullptr) {
        CastGate* gate = xv2p_StageGtFindGate(
            reinterpret_cast<CastGates*>(g_1415681c0->m_gates6f38), code, value);
        if (gate != nullptr && static_cast<int>(g_141587a58.size()) > 0) {
            CastStage* stage = g_141587a58[0];
            if (stage != nullptr) {
                for (int i = 0; i < static_cast<int>(stage->m_entries270.size()); i++) {
                    CastStageEntry* entry = stage->GetEntry(i);
                    if (entry != nullptr && strcmp(entry->m_name28.c_str(), gate->m_name00) == 0) {
                        Eva::EmVector pos;
                        Eva::EmVector dir;
                        sub_140279a10(gate->m_name00, stage, &pos, &dir);
                        SetPosition(&pos, &dir);
                        break;
                    }
                }
            }
        }
    }
    if (g_1415681c0 != nullptr && g_1415681c0->IsGbb()) {
        vf121(1);
    }
    if (sub_140818590()) {
        PlayEffect(2, -1, -1);
    }
    m_request3b0 = -1;
}

void EventCast::StandUp() {
    if (m_state354 == 1 || m_state354 == 8) {
        ProcessRequest();
        return;
    }
    if (IsLocalPlayerChara() && vf68()) {
        JoinAlly();
    }
}

void EventCast::SetRequest(int request, int player) {
    switch (m_state354) {
    case 0:
        m_state354 = 1;
        break;
    case 7:
        m_state354 = 8;
        break;
    }
    m_request3b0 = request;
    m_requestPlayer3b4 = player;
    if (!(m_flagWord2fc & 0x80000) && sub_140818590()) {
        PlayEffect(2, m_request3b0, player);
    }
}

void EventCast::CopyChara(EventCast* other) {
    if (other != nullptr) {
        int costume = other->m_spec40.GetCostume();
        int chara = other->m_spec40.GetChara();
        m_spec40.SetChara(chara, costume);
        m_spec40.SetQuestChara(other->m_spec40.GetQuestCharaId());
        m_value368 = other->m_value368;
    }
}

void EventCast::CopyData(CastData* out) {
    if (m_data38 != nullptr) {
        out->CopyFrom(m_data38);
    }
}

void EventCast::vf44(int value, float time, int extra) {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->OnValue(this, value, time, extra);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->OnValue(this, value, time, extra);
        }
    }
}

void EventCast::vf46(int which) {
    vf47();
}

// Folded by the linker into the shared empty function 0x14001f580.
void EventCast::vf53(int which) {}

void EventCast::vf54(int which, int extra) {}

void EventCast::vf47() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->On47(this);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->On47(this);
        }
    }
}

void EventCast::UpdateDemo() {
    CastBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    CastQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || !IsRaidBossScaled()) {
        return;
    }
    if (quest->m_mode_a00 != nullptr) {
        int mode = quest->m_mode_a00->GetMode();
        if ((mode == 4 || mode == 5) && quest->m_demoa10 != nullptr && sub_14081e530(quest->m_demoa10)) {
            return;
        }
    }
    if (!quest->m_flow930->IsReady(0x20, 0)) {
        sub_140183ff0("CastDemoUpdate wait areachange....");
        return;
    }
    if (quest->m_demo910 != nullptr && quest->m_demo910->IsActive()) {
        return;
    }
    if (quest->m_demo908 != nullptr && sub_140771dd0(quest->m_demo908)) {
        return;
    }
    if (!(m_flagWord2f8 & 0x40)) {
        return;
    }
    for (std::vector<CastEntry>::iterator it = m_entries08.begin(); it != m_entries08.end();) {
        CastEntry entry = *it;
        if (entry.m_code08 != GetCharaCode()) {
            ++it;
            continue;
        }
        int flags = entry.m_flags10;
        if (entry.m_code08 == battle->m_local6f20) {
            if (flags & 2) {
                JoinAlly();
            }
            if (flags & 4) {
                SetState(0, 1);
            }
            if (quest->m_demo910 != nullptr) {
                quest->m_demo910->SetActorMotion(0, m_playerIndex2d4);
            }
            const char* name = entry.m_name18.size() != 0 ? entry.m_name18.c_str() : nullptr;
            if (quest->m_demo910 != nullptr) {
                quest->m_demo910->Setup(entry.m_value00, entry.m_value04, entry.m_code08,
                                        entry.m_value0c, entry.m_value14, name);
                if (quest->m_demo910 != nullptr) {
                    quest->m_demo910->Start(1, 0);
                }
            }
            m_entries08.erase(it);
            return;
        }
        if (!(flags & 1)) {
            ++it;
            continue;
        }
        if (flags & 2) {
            JoinAlly();
        }
        if ((flags & 4) && (m_flagWord2f8 & 2)) {
            SetState(1, 1);
        }
        it = m_entries08.erase(it);
    }
}

void EventCast::AddAttach(unsigned int slot) {
    if (slot < 6) {
        unsigned int bit = 1 << slot;
        if (!(m_attachMask300 & bit)) {
            m_attachMask300 |= bit;
            CreateAttach(slot);
        }
    }
}

int EventCast::GetMaster35c() {
    return m_master35c;
}

int EventCast::GetPlayerIndex() {
    return m_playerIndex2d4;
}

inline int EventCast::GetHypnoValue(int which) {
    if (m_attach428[5] != nullptr) {
        return m_attach428[5]->vf06(AsChara(this), which);
    }
    return -1;
}

int EventCast::GetAttach5Value() {
    return GetHypnoValue(0);
}

const wchar_t* EventCast::GetName() {
    if (m_spec40.GetQuestCharaId() < 0) {
        return g_1415681d0->GetNames()->GetName(m_spec40.GetChara(), m_spec40.GetCostume());
    }
    return m_spec40.GetName();
}

int EventCast::GetSide() {
    if (!sub_140818590()) {
        return 0;
    }
    EventCast* master = GetMaster();
    if (master != nullptr) {
        return master->m_side2f0;
    }
    return -1;
}

int EventCast::IsBusy() {
    int code = GetCharaCode();
    int count = 0;
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_casts960 != nullptr) {
        int n = quest->m_casts960->GetCastCount();
        for (int i = 0; i < n; i++) {
            if (quest->m_casts960 != nullptr) {
                EventCast* cast = quest->m_casts960->GetCast(i);
                if (cast != nullptr && cast->m_playerIndex2d4 != m_playerIndex2d4 &&
                    (cast->m_flagWord2f8 & 0x20) && cast->GetCharaCode() == code &&
                    (cast->m_flagWord2f8 & 0x40) && !cast->IsPlayerSide()) {
                    count++;
                }
            }
        }
    }
    return count;
}

int EventCast::GetCharaCode() {
    if (m_flagWord2f8 & 0x80000) {
        if (IsLocal()) {
            return GetHypnoValue(1);
        }
        return GetHypnoValue(2);
    }
    return m_master35c;
}

void EventCast::vf27(int value) {
    int next = m_value368;
    if (value != -1) {
        next = value;
    }
    if (m_value36c != -1) {
        next = m_value36c;
    }
    m_value368 = next;
}

void EventCast::vf28() {
    m_value368 = -1;
}

void EventCast::vf52() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->On52(this);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->On52(this);
        }
    }
}

void EventCast::vf51() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->On51(this);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->On51(this);
        }
    }
}

void EventCast::vf48() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->On48(this);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->On48(this);
        }
    }
}

int EventCast::vf73(int player) {
    if (m_data38 != nullptr && GetCharaCode() == player && m_state354 != 4 && m_state354 != 5) {
        return 1;
    }
    return 0;
}

int EventCast::vf72() {
    if (g_1415681c0 != nullptr) {
        return vf73(g_1415681c0->m_local6f20);
    }
    return 0;
}

int EventCast::vf77(int value) {
    if ((m_flagWord2f8 & 0x80000) && IsLeaving() && value == m_team34c) {
        return 0;
    }
    return 1;
}

int EventCast::vf92() {
    if ((m_flagWord2fc & 0x40000000) && m_spec40.GetCostume() == 50) {
        return 1;
    }
    return 0;
}

// vf11 calls this out of line in the target although its callers inline
// similar helpers; see the claim notes.
__declspec(noinline) int EventCast::IsActionDone() {
    int done = 1;
    for (int i = 0; i < 6; i++) {
        if (m_attach428[i] != nullptr && HasAttach(i) && !m_attach428[i]->vf04(AsChara(this))) {
            done = 0;
        }
    }
    if (done && vf117()) {
        return 1;
    }
    return 0;
}

int EventCast::IsActionReady() {
    return vf118();
}

int EventCast::vf112() {
    return !m_flags2f8.b19;
}

int EventCast::CanTalk() {
    if (m_flags2f8.b2 && !m_flags2f8.b27 && (HasAttach(2) || m_state358 == 0)) {
        return 1;
    }
    return 0;
}

int EventCast::IsLocalTurn() {
    if (!IsLocal() && !(m_flagWord2fc & 0x8000) && sub_140815700() >= 0 &&
        sub_140816b70() == sub_140815700()) {
        return 1;
    }
    return 0;
}

int EventCast::IsDown() {
    if (m_flagWord2f8 & 0x20) {
        if (IsLocal()) {
            return 1;
        }
        CastQuestSystem* quest = g_1415681b8;
        if (quest == nullptr) {
            return 0;
        }
        if (quest->m_flow930->IsOffline()) {
            return 1;
        }
        int leader = quest->m_flow930->GetLeaderSide();
        if (leader == GetSide()) {
            return 1;
        }
    }
    return 0;
}

int EventCast::vf76() {
    return !m_flags2f8.b14;
}

int EventCast::IsSpawned() {
    if (IsDown()) {
        return 1;
    }
    CastQuestSystem* quest = g_1415681b8;
    CastBattle* battle = g_1415681c0;
    if (battle == nullptr || quest == nullptr) {
        return 0;
    }
    if (((m_flags304 & 0x200) || m_state358 == 0) && !IsLeaving() &&
        (m_kind2dc == 1 || (quest->IsHostSide() && (m_flags304 & 0x10)) || battle->IsGbb())) {
        int code = GetCharaCode();
        if (quest->m_casts960 == nullptr) {
            return quest->m_flow930->IsActive();
        }
        int n = quest->m_casts960->GetCount();
        bool ready = true;
        for (int i = 0; i < n; i++) {
            EventCast* cast = quest->GetCastAt(i);
            if (cast != nullptr && cast != this && (battle->IsGbb() || cast->m_kind2dc == 1) &&
                cast->GetCharaCode() == code && cast->m_role2d8 != 1 && cast->m_role2d8 != 3) {
                ready = false;
            }
        }
        if (ready) {
            return quest->m_flow930->IsActive();
        }
    }
    if (GetSide() < 0) {
        CastQuestSystem* quest2 = g_1415681b8;
        if (quest2 != nullptr && !IsLeaving() && quest2->m_flow930->IsActive()) {
            return 1;
        }
    }
    return 0;
}

int EventCast::vf74() {
    int local = sub_140816b70();
    if (local != GetCharaCode() && m_state354 != 4 && m_state354 != 5 && GetTeam() < 0) {
        return 1;
    }
    return 0;
}

int EventCast::IsLeaving() {
    if (m_state358 == 0) {
        return IsPlayerSide() == 0;
    }
    return 0;
}

int EventCast::IsAttachReady() {
    int done = 1;
    for (int i = 0; i < 6; i++) {
        if (m_attach428[i] != nullptr && HasAttach(i) && !m_attach428[i]->vf04(AsChara(this))) {
            done = 0;
        }
    }
    if (done && (m_flagWord2f8 & 2)) {
        return 1;
    }
    return 0;
}

int EventCast::IsLocalPlayerChara() {
    CastBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        int local = battle->m_local6f20;
        return local == GetCharaCode();
    }
    return 0;
}

int EventCast::HasAttach(unsigned int slot) {
    if (slot < 6) {
        return (m_attachMask300 & (1 << slot)) != 0;
    }
    return 0;
}

void EventCast::Warp(int player, int notify) {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        CastLocator* locator = quest->m_locator920;
        if (locator != nullptr && sub_140816b70() == player) {
            std::string location = locator->GetLocation(m_playerIndex2d4, player);
            SetName(location.c_str(), notify);
        }
    }
}

void EventCast::SetName(const char* name, int notify) {
    Eva::EmVector pos = Eva::EmMathConst::vW;
    Eva::EmVector dir = Eva::EmMathConst::vZ;
    std::string location(name);
    QSTResourceManager* resources;
    if (location.size() == 0 || (resources = QSTResourceManager::GetInstancePtr()) == nullptr ||
        (resources->GetLocator(location.c_str(), nullptr, &pos, &dir) == nullptr &&
         sub_140279a10(location.c_str(), nullptr, &pos, &dir) == nullptr &&
         !FindGbbLocation(location, &pos, &dir))) {
        sub_140279a10("VS_INIT_POS_A_0", nullptr, &pos, &dir);
        if (location.size() != 0 && GetCharaCode() == sub_140816b70() && notify) {
            sub_140183ff0("Warning! LocationName Invalid! [%s]", name);
        }
    }
    SetPosition(&pos, &dir);
}

void EventCast::vf12(float delta) {
    vf120(delta);
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && !quest->m_flow930->IsOffline()) {
        vf13(delta);
    }
}

void EventCast::vf10(float delta) {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        switch (m_role2d8) {
        case 0:
        case 2:
            m_role2d8 = IsLocal() ? 0 : 2;
            if (!sub_140818590()) {
                m_role2d8 = 0;
            }
            break;
        case 1:
        case 3: {
            int leader = quest->m_flow930->GetLeaderSide();
            m_role2d8 = GetSide() == leader ? 1 : 3;
            break;
        }
        }
    }
    if (IsSpawned()) {
        for (int i = 0; i < 6; i++) {
            if (m_attach428[i] != nullptr && HasAttach(i)) {
                m_attach428[i]->vf02(AsChara(this), delta);
            }
        }
    }
    UpdateDemo();
}

void EventCast::vf45() {
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        if (quest->m_observer968 != nullptr) {
            quest->m_observer968->On45(this);
        }
        if (quest->m_mode_a00 != nullptr) {
            quest->m_mode_a00->On45(this);
        }
    }
}

void EventCast::vf144(int request, int player) {
    m_request3b0 = request;
    m_requestPlayer3b4 = player;
    if (player != -1) {
        SetRequest(request, player);
        return;
    }
    m_flags2f8.b3 = 0;
    switch (m_state354) {
    case 1:
        m_state354 = 0;
        break;
    case 8:
        m_state354 = 7;
        break;
    }
}

void EventCast::vf150() {
    m_flagWord2fc &= ~0x800;
    SendCharaState();
}

void EventCast::vf41() {
    m_life308 = m_lifeMax314;
    m_value30c = m_value318;
    m_value310 = m_value31c;
}

void EventCast::SetStats(EventMobBattleParam* param) {
    m_spec40.SetStats(param);
    if (m_state358 == 0) {
        m_spec40.ClampForRaid(param);
    }
}

void EventCast::vf63(int value, const char* name) {
    m_location3b8 = name;
    vf15(GetCharaCode(), value, 1, 2);
}

int EventCast::AddEntry(int value00, int value04, int code, int value0c, int flags, float value14,
                        const char* name, int id) {
    if (id >= 0) {
        unsigned int count = static_cast<unsigned int>(m_entries08.size());
        for (unsigned int i = 0; i < count; i++) {
            CastEntry entry = m_entries08[i];
            if (entry.m_id38 == id) {
                return 0;
            }
        }
    }
    CastEntry entry;
    entry.m_id38 = -1;
    entry.m_value00 = value00;
    entry.m_value04 = value04;
    entry.m_code08 = code;
    entry.m_value0c = value0c;
    entry.m_flags10 = flags;
    entry.m_value14 = value14;
    if (name != nullptr) {
        entry.m_name18 = name;
    }
    entry.m_id38 = id;
    m_entries08.push_back(entry);
    return 1;
}

void EventCast::SendAttach5Event2(int value) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 2, value, -1);
    }
}

void EventCast::SendAttach5Event7(int value) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 7, value, -1);
    }
}

void EventCast::SendAttach5Event8() {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 8, -1, -1);
    }
}

void EventCast::SendAttach5Event1(int value, int extra) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 1, value, extra);
    }
}

void EventCast::SendAttach5Event6() {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 6, -1, -1);
    }
}

void EventCast::Appear() {
    m_flagWord2f8 |= 4;
    if (IsSpawned() && !(m_flagWord2fc & 0x80000)) {
        PlayEffect(0, 1, 0);
    }
    if (vf73(sub_140816b70())) {
        SetAction(1, 2);
    }
    if (vf74()) {
        m_flagWord2fc |= 0x100;
    }
}

void EventCast::SendAttach5Event5(int value) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 5, value, -1);
    }
}

void EventCast::SendAttach5Event4(int value) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 4, value, -1);
    }
}

void EventCast::SendAttach5Event3(int value, int extra) {
    if (m_attach428[5] != nullptr) {
        m_attach428[5]->vf05(AsChara(this), 3, value, extra);
    }
}

void EventCast::SendAttach2Event6(int value) {
    if (m_attach428[2] != nullptr) {
        m_attach428[2]->vf05(AsChara(this), 6, value, -1);
    }
}

void EventCast::SendAttach2Event7() {
    if (m_attach428[2] != nullptr) {
        m_attach428[2]->vf05(AsChara(this), 7, -1, -1);
    }
}

void EventCast::AppearWithEntry(int value00, int value04, int code, int value0c, int flags,
                                const char* name, int id) {
    if (!(m_flagWord2f8 & 0x40)) {
        m_flagWord2f8 |= 4;
        if (IsSpawned() && !(m_flagWord2fc & 0x80000)) {
            PlayEffect(0, 1, 0);
        }
        if (g_1415681c0 != nullptr) {
            vf14(g_1415681c0->m_local6f20);
        }
    }
    AddEntry(value00, value04, code, value0c, flags | 0x1003, 0.0f, name, id);
}

void EventCast::ResetMotion() {
    vf57(0, 0, 0x52, 1, 0);
}

void EventCast::SendCharaState() {
    CastVoiceOwner* owner = g_1415681b8->m_voice940;
    CastVoice* voice = owner != nullptr ? owner->GetVoice() : nullptr;
    if (voice != nullptr) {
        voice->Play(m_spec40.GetChara(), m_spec40.GetCostume(), GetVoiceId(), 13);
    }
    if (voice != nullptr) {
        voice->Play(m_spec40.GetChara(), m_spec40.GetCostume(), -1, 13);
    }
}

void EventCast::SendAttach3Event0(int value) {
    if (m_attach428[3] != nullptr) {
        m_attach428[3]->vf05(AsChara(this), 0, value, -1);
    }
}

void EventCast::Set40c(int a, int b) {
    m_value40c = a;
    m_value410 = b;
}

void EventCast::SetMasterPair(int master, int previous) {
    m_master35c = master;
    m_master360 = previous;
}

void EventCast::SetLife318(float value) {
    float max = g_141112ed8;
    if (g_1415681b8 != nullptr) {
        max = g_1415681b8->GetLifeMax();
    }
    value = value > 0.0f ? value : 0.0f;
    m_value318 = value < max ? value : max;
}

void EventCast::SetGuard(int guard) {
    m_role2d8 = guard;
}

void EventCast::SetTeamSide(int side) {
    m_side2f0 = side;
}

int EventCast::FillSetup(CastSetup* setup) {
    EventCast* master = GetMaster();
    if (master == nullptr || setup == nullptr || (m_state358 >= 2 && m_state358 <= 6)) {
        return 0;
    }
    EventMobSpec* spec = &master->m_spec40;
    if (!sub_1402900c0(spec->GetChara()) || spec->GetQuestCharaId() < 0) {
        return 0;
    }
    CastQuestSystem* quest = g_1415681b8;
    if (GetTeam() >= 0) {
        int id = spec->GetQuestCharaId();
        int count = GetPlayerCount();
        int quest_id = spec->GetQuestCharaId();
        int team = GetTeam();
        if (id < count) {
            if (quest->m_casts960 != nullptr) {
                quest->m_casts960->Register(setup, team, quest_id);
            }
            return 1;
        }
        quest->SetTeam(quest_id, team);
        if (m_flagWord2fc & 0x10) {
            vf90(quest->GetTeamValue(spec->GetQuestCharaId()));
        }
    }
    CastQuestChara* chara = static_cast<CastQuestChara*>(m_spec40.GetQuestChara());
    if (chara == nullptr) {
        return 0;
    }
    setup->m_chara00 = chara->m_chara00;
    setup->m_costume04 = 0;
    setup->m_valuebc = chara->m_value20;
    for (unsigned int i = 0; i < 9; i++) {
        setup->m_skills34[i] = chara->m_skills60[i];
    }
    setup->m_skills34[0] = spec->GetSkill0() >= 0 ? spec->GetSkill0() + sub_1402c5b70(0) : setup->m_skills34[0];
    setup->m_skills34[1] = spec->GetSkill1() >= 0 ? spec->GetSkill1() + sub_1402c5b70(0) : setup->m_skills34[1];
    setup->m_skills34[2] = spec->GetSkill2() >= 0 ? spec->GetSkill2() + sub_1402c5b70(0) : setup->m_skills34[2];
    setup->m_skills34[3] = spec->GetSkill3() >= 0 ? spec->GetSkill3() + sub_1402c5b70(0) : setup->m_skills34[3];
    setup->m_skills34[4] = spec->GetSkill4() >= 0 ? spec->GetSkill4() + sub_1402c5b70(1) : setup->m_skills34[4];
    setup->m_skills34[5] = spec->GetSkill5() >= 0 ? spec->GetSkill5() + sub_1402c5b70(1) : setup->m_skills34[5];
    setup->m_skills34[6] = spec->GetSkill6() >= 0 ? spec->GetSkill6() + sub_1402c5b70(2) : setup->m_skills34[6];
    setup->m_skills34[7] = spec->GetSkill7() >= 0 ? spec->GetSkill7() + sub_1402c5b70(4) : setup->m_skills34[7];
    for (unsigned int i = 0; i < 5; i++) {
        setup->m_stats_a0[i] = chara->m_stats28[i];
    }
    *reinterpret_cast<int*>(reinterpret_cast<unsigned char*>(setup) + 0xc0) = chara->m_value24;
    setup->m_value30 = chara->m_value04;
    setup->m_partsb4 = chara->m_parts22;
    setup->m_partsb8 = chara->m_parts22;
    setup->m_type20 = chara->m_type74;
    setup->m_parts24 = chara->m_parts76;
    setup->m_parts26 = chara->m_parts78;
    setup->m_parts28 = chara->m_parts7e;
    setup->m_parts2a = chara->m_parts82;
    setup->m_parts2c = chara->m_parts86;
    setup->m_parts2e = chara->m_parts7a;
    return 1;
}

void EventCast::FillLobbyEntry(CastSetup* setup) {
    EventCast* master = GetMaster();
    if (master == nullptr || setup == nullptr || (m_state358 >= 2 && m_state358 <= 6) ||
        !(master->m_flagWord2fc & 0x40000000) || master->m_spec40.GetQuestCharaId() >= 0) {
        return;
    }
    CastQuestSystem* quest = g_1415681b8;
    if (!quest->m_flow930->IsOffline() && !IsLocal() && m_state358 == 0) {
        return;
    }
    if (GetTeam() < 0) {
        return;
    }
    Lobby::LobbyCharaEntry entry;
    entry.Clear();
    CastLobbyTable* table = reinterpret_cast<CastLobbyTable*>(g_141568240);
    if (GetTeam() >= 0) {
        if (GetTeam() < sub_140816010()) {
            table->Get(&entry, GetTeam());
        } else {
            Lobby::LobbyCharaEntry* chara =
                static_cast<Lobby::LobbyCharaEntry*>(master->m_spec40.GetQuestChara());
            if (chara != nullptr) {
                entry = *chara;
            }
        }
    }
    sub_1404c0f90(master->m_value364, setup, &entry);
    short* parts = reinterpret_cast<short*>(reinterpret_cast<unsigned char*>(&entry) + 0x22);
    if (m_spec40.GetParts() >= 0) {
        setup->m_partsb4 = m_spec40.GetParts();
        setup->m_partsb8 = m_spec40.GetParts();
        *parts = static_cast<short>(m_spec40.GetParts());
    }
    m_spec40.SetParts(*parts);
    quest->RegisterEntry(&entry, GetTeam());
}

// Load inlines this body; other units call ApplySetup.
__forceinline void EventCast::ApplySetupBody(CastSetup* setup) {
    EventCast* master = GetMaster();
    if (master == nullptr || setup == nullptr) {
        return;
    }
    CastQuestSystem* quest = g_1415681b8;
    int previous = setup->m_chara00;
    EventMobSpec* spec = &master->m_spec40;
    setup->m_chara00 = spec->GetChara();
    setup->m_costume04 = spec->GetCostume();
    setup->m_type20 = spec->GetType();
    setup->m_kind18 = m_kind2dc;
    setup->m_level1c = m_level2f4;
    m_role2d8 = m_state358 == 0 ? IsPlayerSide() != 0 : 1;
    setup->m_ally14 = m_role2d8;
    if (IsLeaving() && previous < 0 && !IsLocal()) {
        setup->m_ally14 = 1;
    }
    if (m_state358 == 0 && IsPlayerSide()) {
        setup->m_ally14 = 1;
    }
    if (GetTeam() >= 0 && GetTeam() >= sub_140816010()) {
        CastQuestSystem* system = g_1415681b8;
        system->ReleaseTeam(GetTeam());
    }
    FillSetup(setup);
    if (m_flagWord2fc & 0x1000000) {
        const void* table = g_141568238->GetData(1);
        if (table != nullptr) {
            CastBlastRecord* record = nt_ki_blast_type_1402C5870(table, setup->m_chara00, setup->m_costume04, 0);
            if (record != nullptr) {
                int super = sub_1402c5b70(0);
                int ultimate = sub_1402c5b70(1);
                int evasive = sub_1402c5b70(2);
                m_spec40.SetSkill0(record->m_skills08[0] - super);
                m_spec40.SetSkill1(record->m_skills08[1] - super);
                m_spec40.SetSkill2(record->m_skills08[2] - super);
                m_spec40.SetSkill3(record->m_skills08[3] - super);
                m_spec40.SetSkill4(record->m_skills08[4] - ultimate);
                m_spec40.SetSkill5(record->m_skills08[5] - ultimate);
                m_spec40.SetSkill6(record->m_skills08[6] - evasive);
            }
        }
        if (!sub_140818df0(6)) {
            int parts = g_141568318->GetParts(setup->m_chara00, setup->m_costume04);
            m_spec40.SetParts(parts);
        }
    }
    if (static_cast<int>(m_flagWord2fc) < 0) {
        const void* table = g_141568238->GetData(1);
        if (table != nullptr) {
            CastBlastRecord* record = nt_ki_blast_type_1402C5870(table, setup->m_chara00, 0, 50);
            if (record != nullptr) {
                int super = sub_1402c5b70(0);
                int ultimate = sub_1402c5b70(1);
                int evasive = sub_1402c5b70(2);
                m_spec40.SetSkill0(record->m_skills08[0] - super);
                m_spec40.SetSkill1(record->m_skills08[1] - super);
                m_spec40.SetSkill2(record->m_skills08[2] - super);
                m_spec40.SetSkill3(record->m_skills08[3] - super);
                m_spec40.SetSkill4(record->m_skills08[4] - ultimate);
                m_spec40.SetSkill5(record->m_skills08[5] - ultimate);
                m_spec40.SetSkill6(record->m_skills08[6] - evasive);
            }
        }
        if (!sub_140818df0(6)) {
            int parts = g_141568318->GetParts(setup->m_chara00, setup->m_costume04);
            m_spec40.SetParts(parts);
        }
    }
    FillLobbyEntry(setup);
    vf116(setup);
    if (m_value39c == 0) {
        int unlocked = m_state358 == 0 || (m_flagWord2fc & 0x40000000) ? 1 : 0;
        spec->ApplySkills(reinterpret_cast<EventMobSkillSet*>(setup), unlocked, m_flags2fc.b30,
                          (m_flags304 >> 7) & 1);
    } else {
        spec->ApplySubSkills(reinterpret_cast<EventMobSkillSet*>(setup));
    }
    if (quest->m_observer968 != nullptr) {
        quest->m_observer968->OnSetup(setup, this);
    }
    if (quest->m_mode_a00 != nullptr) {
        quest->m_mode_a00->OnSetup(setup, this);
    }
    m_flagWord2fc &= ~0x40;
}

void EventCast::ApplySetup(CastSetup* setup) {
    ApplySetupBody(setup);
}

void EventCast::SetLife318Spec(float value) {
    float max = g_141112ed8;
    if (g_1415681b8 != nullptr) {
        max = g_1415681b8->GetLifeMax();
    }
    value = value > 0.0f ? value : 0.0f;
    value = value < max ? value : max;
    m_value318 = value;
    m_spec40.SetStat2(value);
}

void EventCast::CopySkills(EventCast* other) {
    EventMobSpec* spec = &other->m_spec40;
    m_spec40.SetSkill0(spec->GetSkill0());
    m_spec40.SetSkill1(spec->GetSkill1());
    m_spec40.SetSkill2(spec->GetSkill2());
    m_spec40.SetSkill3(spec->GetSkill3());
    m_spec40.SetSkill4(spec->GetSkill4());
    m_spec40.SetSkill5(spec->GetSkill5());
    m_spec40.SetSkill6(spec->GetSkill6());
    m_spec40.SetSkill7(spec->GetSkill7());
}

void EventCast::Setup(void* party, CastData* data) {
    CastQuestSystem* quest = g_1415681b8;
    m_data38 = data;
    m_data288.CopyFrom(data);
    m_level2f4 = m_spec40.Load(quest->m_records928->Find(m_data38), m_data288.m_kind1c);
    int index = 0;
    CastSetup* setup = nullptr;
    if (m_data38 != nullptr) {
        int kind = m_data38->m_value18;
        if ((kind == 0 || (kind == 2 && sub_14080aae0(m_spec40.GetCode()))) && m_data38->m_value04 >= 0 &&
            m_data38->m_value04 < GetPlayerCount()) {
            int player = m_data38->m_value04;
            setup = reinterpret_cast<CastSetup*>(static_cast<unsigned char*>(party) + 0x64) + player;
            index = sub_140092930(party, player);
        }
    }
    Init(setup);
    vf02(party);
    int alternate = (m_flags304 >> 7) & 1;
    if (alternate) {
        if (m_playerIndex2d4 != 0) {
            alternate = 0;
        }
        m_spec40.LoadParts(alternate ^ 1);
        m_value36c = m_spec40.GetParts20();
    }
    Load(setup, party, index);
    m_dirty458 = 1;
    Snapshot();
}

void EventCast::Set414(int a, int b) {
    m_value414 = a;
    m_value418 = b;
    m_value41c = a;
    m_value420 = b;
}

void EventCast::vf15(int unused, int code, int master, int state) {
    if (master && GetCharaCode() != code) {
        SetMaster(code);
        g_14157f958->Reset(m_playerIndex2d4);
        SetRequest(state, code);
    }
    SetTeamSide(-1);
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_mode_a00 != nullptr) {
        int mode = quest->m_mode_a00->GetMode();
        if ((mode == 4 || mode == 5) && (m_role2d8 == 1 || m_role2d8 == 3)) {
            CastNet* net = g_14157f968;
            net->Send(-1, static_cast<unsigned short>(code), GetTeam(), 1, 2);
        }
    }
    if (g_1415681c0 != nullptr && g_1415681c0->IsGbb() && (m_role2d8 == 1 || m_role2d8 == 3)) {
        CastNet* net = g_14157f968;
        net->Send(-1, static_cast<unsigned short>(code), GetTeam(), 1, 2);
    }
}

void EventCast::SetFlag16() {
    m_flagWord2f8 |= 0x10000;
}

void EventCast::ClearFlag16() {
    m_flagWord2f8 &= ~0x10000;
}

void EventCast::SetScale(int scale) {
    if (!IsLocal()) {
        m_scale3a0 = static_cast<float>(scale);
    }
}

void EventCast::Refresh() {
    CastRefresher* refresher = sub_140064940();
    if (refresher != nullptr) {
        refresher->Refresh(m_playerIndex2d4);
    }
}

void EventCast::vf11(float delta) {
    m_timer3d8 -= delta;
    if (m_timer3d8 < 0.0f) {
        m_timer3d8 = 0.0f;
    }
    m_value37c -= delta;
    if (m_value37c < 0.0f) {
        m_value37c = 0.0f;
    }
    if (m_flags2fc.b22) {
        m_timer3dc += delta;
        if (m_timer3dc >= g_141112ee4) {
            m_flags2fc.b22 = 0;
            m_timer3dc = 0.0f;
        }
    }
    int state = m_state358;
    if (state != 3 && state != 4 && !(m_flagWord2fc & 2) && !(m_flags304 & 4) && !(m_flags304 & 1) &&
        state != 0) {
        EventCast* master;
        if (!vf94() || (master = GetMaster()) == nullptr || master->m_state358 != 0) {
            if (IsActionDone() && (m_flagWord2f8 & 0x1000) && m_state354 != 5) {
                CastQuestSystem* quest = g_1415681b8;
                if (quest == nullptr || quest->m_demo910 == nullptr || !quest->m_demo910->IsActive()) {
                    m_value378 += delta;
                    if (m_value378 > m_value374) {
                        vf18();
                        if (!(m_flagWord2fc & 1) && m_state354 != 5) {
                            m_state354 = 5;
                            m_flags2f8.b1 = 1;
                            m_flags2f8.b2 = 0;
                            m_flags2f8.b7 = 1;
                            m_flags2f8.b10 = 1;
                            m_flags2f8.b22 = 0;
                            if (IsSpawned() && !(m_flagWord2fc & 0x80000)) {
                                PlayEffect(0, 0, 0);
                            }
                        }
                    }
                }
            }
        }
    }
    m_dirty458 = 1;
}

void EventCast::Snapshot() {
    EventCast* master = GetMaster();
    if (master != nullptr && m_dirty458 != 0) {
        m_snapLife45c = master->m_life308;
        m_snapChara460 = GetCharaCode();
        m_snapState464 = m_state354;
        m_snapFlags468 = m_flagWord2f8;
        m_snapFlags46c = m_flagWord2fc;
        CastQuestSystem* quest = g_1415681b8;
        if (quest != nullptr && quest->m_voice940 != nullptr && quest->m_voice940->m_enabled7c != 0) {
            m_chara3a8 = GetCharaCode();
        }
        m_dirty458 = 0;
    }
}

void EventCast::Init(CastSetup* setup) {
    strcpy(m_data38->m_code08, m_spec40.GetCode());
    CastData* data = m_data38;
    m_playerIndex2d4 = data->m_id00;
    m_kind2dc = data->m_kind1c;
    m_value2e0 = data->m_value30;
    m_side2f0 = -1;
    m_flags304 = data->m_flags34;
    m_team34c = data->m_value04;
    m_value350 = -1;
    m_state354 = 0;
    m_master35c = data->m_chara10;
    m_chara3a8 = data->m_chara10;
    if (m_master35c == 72 && g_1415681b8 != nullptr) {
        m_master35c = g_1415681b8->m_chara448;
        m_chara3a8 = m_master35c;
    }
    m_master360 = -1;
    m_value3a4 = -1;
    m_value368 = -1;
    m_value36c = m_spec40.GetParts20();
    m_value370 = m_spec40.GetValue24();
    m_value374 = static_cast<float>(m_data38->m_value28);
    m_value378 = 0.0f;
    m_value37c = 0.0f;
    m_owner380 = m_data38->m_id00;
    m_value3f0 = -1;
    m_value3f4 = -1;
    m_value3f8 = -1;
    m_skin3fc = m_spec40.GetValue18();
    m_value400 = -1;
    m_value404 = m_data38->m_value24;
    m_value408 = m_data38->m_value2c;
    m_value388 = 0;
    m_value38c = 0;
    m_value40c = -1;
    m_value410 = -1;
    m_scale3a0 = 0.0f;
    m_move384 = m_data38->m_move38;
    m_request3b0 = -1;
    m_requestPlayer3b4 = -1;
    m_location3b8 = "";
    m_value3ac = 0;
    m_value414 = -1;
    m_value418 = -1;
    m_spec40.SetSubSkill0(m_data38->m_subSkills3a[0] >= 0 ? m_data38->m_subSkills3a[0] : -1);
    m_spec40.SetSubSkill1(m_data38->m_subSkills3a[1] >= 0 ? m_data38->m_subSkills3a[1] : -1);
    m_spec40.SetSubSkill2(m_data38->m_subSkills3a[2] >= 0 ? m_data38->m_subSkills3a[2] : -1);
    m_spec40.SetSubSkill3(m_data38->m_subSkills3a[3] >= 0 ? m_data38->m_subSkills3a[3] : -1);
    m_spec40.SetSubSkill4(m_data38->m_subSkills3a[4] >= 0 ? m_data38->m_subSkills3a[4] : -1);
    m_spec40.SetSubSkill5(m_data38->m_subSkills3a[5] >= 0 ? m_data38->m_subSkills3a[5] : -1);
    m_spec40.SetSubSkill6(m_data38->m_subSkills3a[6] >= 0 ? m_data38->m_subSkills3a[6] : -1);
    m_spec40.SetSubSkill7(m_data38->m_subSkills3a[7] >= 0 ? m_data38->m_subSkills3a[7] : -1);
    m_spec40.SetSubSkill8(m_data38->m_subSkills3a[8] >= 0 ? m_data38->m_subSkills3a[8] : -1);
    if (setup != nullptr) {
        setup->m_subSkills46[0] = m_spec40.GetSubSkill0();
        setup->m_subSkills46[1] = m_spec40.GetSubSkill1();
        setup->m_subSkills46[2] = m_spec40.GetSubSkill2();
        setup->m_subSkills46[3] = m_spec40.GetSubSkill3();
        setup->m_subSkills46[4] = m_spec40.GetSubSkill4();
        setup->m_subSkills46[5] = m_spec40.GetSubSkill5();
        setup->m_subSkills46[6] = m_spec40.GetSubSkill6();
        setup->m_subSkills46[7] = m_spec40.GetSubSkill7();
        setup->m_subSkills46[8] = m_spec40.GetSubSkill8();
        setup->m_level1c = m_level2f4;
    }
    SetFlag2f8(4, m_data38->m_value14 == 1);
    SetFlag2f8(8, m_data38->m_value14 == 0);
    SetFlag2f8(2, m_flags304 & 4);
    SetFlag2f8(0x1000, sub_140815ea0());
    m_flags2f8.b8 = 1;
    vf115(m_data38, &m_spec40);
    m_flags2f8.b5 = 1;
}

void EventCast::Load(CastSetup* setup, void* party, int index) {
    if (!IsLeaving()) {
        m_spec40.SetScaled(1);
    }
    EventCast* master = GetMaster();
    if (master == nullptr) {
        return;
    }
    EventMobSpec* spec = &master->m_spec40;
    if (spec->GetCostume() <= 0) {
        const void* table = g_141568238->GetData(0);
        if (table != nullptr) {
            CastCharaRecord* record = sub_1402c5560(table, spec->GetChara());
            if (record != nullptr) {
                short parts = record->m_parts18;
                spec->SetChara(spec->GetChara(), parts < 0 ? 0 : parts);
            }
        }
    }
    CastResources* resources = g_141568318;
    if (resources == nullptr) {
        return;
    }
    int alternate = (m_level2f4 >> 6) & 1;
    float hp = 0.0f;
    float ki = 0.0f;
    float stamina = 0.0f;
    CastSetup local;
    sub_140092430(&local);
    ApplySetupBody(&local);
    bool online = g_141568310->GetSession()->IsOnline();
    resources->Load(&local, &stamina, &ki, &hp, party, alternate, online, index);
    if (setup != nullptr) {
        setup->m_ally14 = local.m_ally14;
    }
    spec->GetPoolStats(&stamina, &ki, &hp);
    m_life308 = (master->m_flags304 & 4) ? 0.0f : stamina;
    m_value310 = ki;
    m_value30c = hp;
    m_lifeMax314 = stamina;
    SetKi31c(ki);
    SetLife318(hp);
    m_scale3a0 = m_spec40.GetScale();
    if (sub_140816dd0(m_spec40.GetChara(), m_spec40.GetCostume())) {
        m_flagWord2fc |= 0x200000;
    }
}

void EventCast::CreateAttach(unsigned int slot) {
    Attach::AttachRoll*& attach = m_attach428[slot];
    if (attach != nullptr) {
        return;
    }
    Attach::AttachRoll* created = nullptr;
    switch (slot) {
    case 0:
        created = XG_NEW Attach::AttachRegenerate();
        break;
    case 1:
        created = XG_NEW Attach::AttachPowerUp();
        break;
    case 2:
        created = XG_NEW Attach::AttachAllProducation();
        break;
    case 3:
        created = XG_NEW Attach::AttachMaster();
        break;
    case 4:
        created = XG_NEW Attach::AttachOdekake();
        break;
    case 5:
        created = XG_NEW Attach::AttachHypno();
        break;
    }
    attach = created;
    created->vf01(AsChara(this), AsParam(m_data38), AsOwner(&m_spec40));
}

void EventCast::ForEach(void (*fn)(EventCast*, int), int value) {
    if (m_links2e8 == nullptr) {
        if (fn != nullptr) {
            fn(this, value);
        }
        return;
    }
    unsigned int count = static_cast<unsigned int>(m_links2e8->m_casts08.size());
    for (unsigned int i = 0; i < count; i++) {
        EventCast* cast = m_links2e8->m_casts08[i];
        if (cast != nullptr && fn != nullptr) {
            fn(cast, value);
        }
    }
}

void EventCast::ForEach(void (*fn)(EventCast*)) {
    if (m_links2e8 == nullptr) {
        if (fn != nullptr) {
            fn(this);
        }
        return;
    }
    unsigned int count = static_cast<unsigned int>(m_links2e8->m_casts08.size());
    for (unsigned int i = 0; i < count; i++) {
        EventCast* cast = m_links2e8->m_casts08[i];
        if (cast != nullptr && fn != nullptr) {
            fn(cast);
        }
    }
}

int EventCast::ForAll(int (*fn)(EventCast*, int), int value) {
    if (fn == nullptr) {
        return 0;
    }
    if (m_links2e8 == nullptr) {
        return fn(this, value);
    }
    unsigned int count = static_cast<unsigned int>(m_links2e8->m_casts08.size());
    int all = 1;
    for (unsigned int i = 0; i < count; i++) {
        EventCast* cast = m_links2e8->m_casts08[i];
        if (cast != nullptr && !fn(cast, value)) {
            all = 0;
        }
    }
    return all;
}

int EventCast::ForAll(int (*fn)(EventCast*)) {
    if (fn == nullptr) {
        return 0;
    }
    if (m_links2e8 == nullptr) {
        return fn(this);
    }
    unsigned int count = static_cast<unsigned int>(m_links2e8->m_casts08.size());
    int all = 1;
    for (unsigned int i = 0; i < count; i++) {
        EventCast* cast = m_links2e8->m_casts08[i];
        if (cast != nullptr && !fn(cast)) {
            all = 0;
        }
    }
    return all;
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
