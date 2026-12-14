#include "Game/Quest/Attach/AttachMaster.h"
#include <cmath>
#include "Eva/EmMath.h"
#include "Game/Quest/Attach/AttachChara.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Save data, the quest session and script, and helpers.
struct MasterSaveRecord {
    void GetFriendship(const unsigned char* master, unsigned short* value);  // sub_14083dc50
    void Touch();                                                           // sub_14082a370
};
struct MasterSaveData {
    MasterSaveRecord* GetRecord();  // ret_this_140020b50
};
struct MasterSaveProfile {
    int GetMaster();  // sub_1408506c0
};
struct MasterSaveSystem {
    MasterSaveProfile* GetProfile();  // sub_140828ce0
    MasterSaveData* GetData();        // nt_savesync_140828bd0
};
extern MasterSaveSystem* g_141568310;

struct MasterSession {
    int GetPlayer();  // sub_140805e60
    int IsHost();     // sub_1408064f0
};
struct MasterQuestMap {
    int GetCount();                                  // sub_1407e2eb0
    Attach::AttachChara* GetCast(int index);         // sub_1407e2e30
    int IsMaster(int index);                         // sub_1407e36f0
};
struct MasterScript {
    void Post(int a, int kind, int stage, int point, float wait, void* arg);  // sub_1407e8980
    void SetActor(int a, int index);                                           // sub_1407e8970
    void Play(int index, int a, int b, int c, int d, int e, int f);            // sub_1407e89a0
    void Start(int a, int b);                                                  // sub_1407e88c0

    unsigned char m_unknown00[0x8];
    int m_busy08;
};
struct MasterQuestSystem {
    void SetTeamFlag(int team, int flag);  // sub_1408123b0

    unsigned char m_unknown000[0x910];
    MasterScript* m_script910;
    unsigned char m_unknown918[0x930 - 0x918];
    MasterSession* m_session930;
    unsigned char m_unknown938[0x960 - 0x938];
    MasterQuestMap* m_map960;
};
extern MasterQuestSystem* g_1415681b8;

struct MasterLocal {
    int GetIndex();             // sub_140092050
    int IsOnline(int flag);     // sub_140092850
};
struct MasterPlayer {
    const Eva::EmVector& GetPos() const { return *reinterpret_cast<const Eva::EmVector*>(m_pos1a70); }
    unsigned char m_unknown0000[0x1a70];
    float m_pos1a70[4];
};
struct MasterBattleSystem {
    unsigned char m_unknown0000[0x7c];
    MasterLocal m_local7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    MasterPlayer* m_players3a58[14];
    unsigned char m_unknown3ac8[0x6f20 - 0x3ac8];
    int m_stage6f20;
};
extern MasterBattleSystem* g_1415681c0;

int GetCastCount();                 // sub_140816010
int GetPlayerCountIndex();          // sub_1408159f0
void* FindMapObject(const char* name, Eva::EmVector* pos, Eva::EmVector* dir);  // sub_140815c00
int CanFight(int state);            // sub_140120650

namespace Attach {

int GetCharaId(const char* code);   // sub_140290000
int IsMasterChara(int pad);         // sub_1402900c0
void FormatName(char* output, const char* format, ...);  // sub_140032a20

// A friendship range and the bonus it gives.
struct MasterFriendship {
    unsigned int m_min;
    unsigned int m_max;
    unsigned int m_bonus;
};
// dat_141112e70: {0, 100, 0}, {101, 200, 5}, {201, 400, 10}, {401, 700, 13},
// {701, 900, 16}, {901, 1000, 20}.

// A life threshold (percent) and the chance it adds.
struct MasterChance {
    float m_life;
    float m_chance;
};
// dat_141112eb8 (offline): {50, 5}, {30, 10}; dat_141112ec8 (online): {90, 5}, {80, 10}.



extern const MasterFriendship g_141112e70[6];
extern const MasterChance g_141112eb8[2];
extern const MasterChance g_141112ec8[2];
extern const float g_141112e38[14];  // chance by player count: 0, 10, then 20

AttachMaster::AttachMaster() : m_master08(-1), m_stage0c(-1), m_bonus10(0.0f), m_step14(0) {
}

void AttachMaster::vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) {
    m_bonus10 = 0.0f;
    m_master08 = g_141568310->GetProfile()->GetMaster();
    MasterSaveData* save = g_141568310->GetData();
    if (g_1415681b8->m_session930->IsHost() && save != nullptr &&
        static_cast<unsigned int>(m_master08) <= 0x27) {
        unsigned char master = static_cast<unsigned char>(m_master08);
        unsigned short friendship;
        save->GetRecord()->GetFriendship(&master, &friendship);
        unsigned int value = friendship;
        for (int i = 0; i < 6; i++) {
            if (value <= g_141112e70[i].m_max && value >= g_141112e70[i].m_min) {
                m_bonus10 += static_cast<float>(g_141112e70[i].m_bonus);
            }
        }
    }
}

int AttachMaster::vf04(AttachChara* chara) {
    if (g_1415681c0 != nullptr && g_1415681c0->m_stage6f20 == m_stage0c) {
        return 0;
    }
    return 1;
}

void AttachMaster::vf03() {
    m_step14 = 0;
    m_stage0c = -1;
}

void AttachMaster::vf05(AttachChara* chara, int kind, int value, int extra) {
    if (kind == 0) {
        m_stage0c = value;
    }
}

void AttachMaster::vf02(AttachChara* chara, float delta) {
    if (CanJoin(chara)) {
        chara->m_flags2f8 |= 4;
        if (chara->IsSpawned() && !(chara->m_flags2fc & 0x80000)) {
            chara->PlayEffect(0, 1, 0);
        }
        chara->SetMaster(m_stage0c);
        chara->SetAction(0, 1);
    }
    if ((chara->m_flags468 & 0x10) && !(chara->m_flags2f8 & 0x10)) {
        MasterQuestSystem* quest = g_1415681b8;
        if (quest != nullptr) {
            quest->SetTeamFlag(chara->GetTeam(), 0);
        }
        chara->m_flags2f8 |= 0x40000;
        Join(chara);
        chara->PlayEffect(12, 0, 0);
    }
}

int AttachMaster::CanJoin(AttachChara* chara) {
    MasterQuestSystem* quest = g_1415681b8;
    int online = g_1415681c0->m_local7c.IsOnline(1);
    if ((chara->m_flags2f8 & 0x40000) || m_step14 >= 2 || m_stage0c == -1) {
        return 0;
    }
    if (quest->m_script910 != nullptr && quest->m_script910->m_busy08 != 0) {
        return 0;
    }
    int found = 0;
    for (int i = 0; i < GetCastCount(); i++) {
        if (quest->m_map960 != nullptr && quest->m_map960->IsMaster(i)) {
            found = 1;
        }
    }
    if (!found) {
        return 0;
    }
    if (g_1415681c0 != nullptr && g_1415681c0->m_stage6f20 != m_stage0c) {
        return 0;
    }
    int player = quest->m_session930->GetPlayer();
    if (player < 0 || quest->m_map960 == nullptr || player >= quest->m_map960->GetCount()) {
        return 0;
    }
    AttachChara* cast = quest->m_map960->GetCast(player);
    if (cast == nullptr || !IsMasterChara(cast->m_account40.GetPadIndex())) {
        return 0;
    }
    g_141568310->GetData()->GetRecord()->Touch();
    AttachBody* body = cast->GetBody();
    if (body == nullptr || !CanFight(body->m_state15c0)) {
        return 0;
    }
    float life = cast->m_life308 / cast->m_lifeMax314 * 100.0f;
    const MasterChance* chances = online ? g_141112ec8 : g_141112eb8;
    for (int i = m_step14; i < 2; i++) {
        MasterChance entry = chances[i];
        if (entry.m_life > life) {
            float chance = entry.m_chance;
            chance += m_bonus10;
            chance += g_141112e38[GetPlayerCountIndex()];
            if (chance > 0.0f) {
                m_step14 = 2;
                return 1;
            }
            m_step14 = i;
        }
    }
    return 0;
}

namespace {
inline float Distance(const Eva::EmVector& a, const Eva::EmVector& b) {
    Eva::EmVector d = a - b;
    return std::sqrt(d.y * d.y + d.x * d.x + d.z * d.z);
}
}  // namespace

void AttachMaster::Join(AttachChara* chara) {
    MasterQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    int pad = chara->m_account40.GetPadIndex();
    int id = GetCharaId("DDR");
    MasterBattleSystem* battle = g_1415681c0;
    int kind = id == pad ? 4 : 0x12;
    int i = 0;
    int point = -1;
    Eva::EmVector pos = Eva::EmMathConst::vW;
    float nearest = 99999.0f;
    int result;
    int local = battle->m_local7c.GetIndex();
    MasterPlayer* player = static_cast<unsigned int>(local) < 14 ? battle->m_players3a58[local] : nullptr;
    if (player != nullptr) {
        while (true) {
            char name[0x80];
            FormatName(name, "MSTSPASS_%d", i);
            if (FindMapObject(name, &pos, nullptr) == nullptr) {
                break;
            }
            if (Distance(player->GetPos(), pos) < nearest) {
                point = i;
                nearest = Distance(player->GetPos(), pos);
            }
            i++;
        }
        result = point < 0 ? point : point + 1000;
    } else {
        result = 0;
    }
    if (quest->m_script910 != nullptr) {
        quest->m_script910->Post(0, kind, m_stage0c, result, 0.0f, nullptr);
    }
    int index = chara->GetPlayerIndex();
    if (quest->m_script910 != nullptr) {
        quest->m_script910->SetActor(0, index);
    }
    index = chara->GetPlayerIndex();
    if (quest->m_script910 != nullptr) {
        quest->m_script910->Play(index, 1, 0xf, 0x12, 1000, 1, 0);
    }
    if (quest->m_script910 != nullptr) {
        quest->m_script910->Start(1, 0);
    }
}

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
