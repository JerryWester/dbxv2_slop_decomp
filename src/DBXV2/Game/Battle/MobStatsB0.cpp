#include "Game/Battle/MobStatsB0.h"
#include "Game/Battle/Mob.h"
#include <cstring>
#include <type_traits>

namespace XG { namespace Game { namespace Battle {

// Rates of the whole battle; the first five are for boost kind 1, the next for kind 2.
struct StatsRates {
    unsigned char m_pad00[0xb0];
    float m_rateb0;
    float m_rateb4;
    float m_rateb8;
    float m_ratebc;
    float m_ratec0;
    float m_ratec4;
    float m_ratec8;
    float m_ratecc;
    float m_rated0;
    float m_rated4;
    unsigned char m_padd8[0x30];
    float m_leader108;  // ultimate attacks on the leader of a team (GUESS)
};
struct StatsRateHolder {
    const StatsRates* Get();  // sub_1402f5220
};
struct StatsPlayers {
    int IsOnline(int flag);                       // sub_140092850
    float GetAttackRate(int index);               // sub_140091e90 (GUESS: name)
    float GetDefenceRate(int index, int isEcho);  // sub_140091f20 (GUESS: name)
    int Func0928D0();                             // sub_1400928d0
    unsigned char m_pad0000[0x1b98];
    float m_levelRate1b98;
};
struct StatsBattleSys {
    int IsGbbMode();         // xv2p_ProtectIsGbbMode, 0x140086cb0
    int GetTeam(int index);  // sub_140155020
    StatsPlayers* GetPlayers() { return reinterpret_cast<StatsPlayers*>(m_pad0000 + 0x7c); }
    Mob* GetMob(int index) { return static_cast<unsigned int>(index) < 14 ? m_mobs3a58[index] : nullptr; }
    unsigned char m_pad0000[0x3a58];
    Mob* m_mobs3a58[14];
};
struct StatsQuestMode {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03(); virtual void vf04();
    virtual void vf05(); virtual void vf06(); virtual void vf07(); virtual void vf08(); virtual void vf09();
    virtual void vf10(); virtual void vf11(); virtual void vf12(); virtual void vf13(); virtual void vf14();
    virtual void vf15(); virtual void vf16(); virtual void vf17();
    virtual int GetRule();            // [18] +0x90
    virtual int GetLeader(int team);  // [19] +0x98
    int IsRule7() { return GetRule() == 7; }
};
struct StatsQuestSys {
    int IsGbb();              // sub_140816f80 (GUESS: name)
    int GetLeader(int team);  // 0x1401183f0
    int IsRule7() {
        return m_mode_a00 != nullptr && m_mode_a00->IsRule7();
    }
    unsigned char m_pad000[0x9f0];
    StatsQuestMode* m_mode9f0;
    unsigned char m_pad9f8[0x08];
    StatsQuestMode* m_mode_a00;
};
extern StatsRateHolder* g_stats_rate_holder;  // dat_141568320
extern StatsBattleSys* g_stats_battle_sys;    // dat_1415681c0
extern StatsQuestSys* g_stats_quest_sys;      // dat_1415681b8

// Whether an ultimate attack (slots 4 and 5) hits the leader of a team in a raid (GUESS).
static __forceinline bool IsUltimateOfLeader(StatsBattleSys* sys, int index, int slot) {
    if (slot != 4 && slot != 5) {
        return false;
    }
    if (!sys->IsGbbMode() || !sys->GetPlayers()->Func0928D0()) {
        return false;
    }
    StatsQuestSys* quest = g_stats_quest_sys;
    if (quest == nullptr) {
        return false;
    }
    Mob* mob = sys->GetMob(index);
    if (mob == nullptr) {
        return false;
    }
    int id = mob->GetEventId();
    return quest->GetLeader(sys->GetTeam(index)) == id;
}

static_assert(std::is_trivially_copyable<MobStatsB0>::value, "stat view stays trivial");
static_assert(std::is_trivial<MobStatsB0>::value, "no implicit initialization changes");

void MobStatsB0::ResetAdditive() {
    std::memset(this, 0, sizeof(*this));
}

void MobStatsB0::ResetMultiplicative() {
    std::memset(this, 0, offsetof(MobStatsB0, m_factor054));
    m_recoverable058 = 0.0f;
    m_ki05c = 0.0f;
    m_unknown064 = 0;
    m_value068 = 0.0f;
    m_unknown06c = 0;
    m_count070 = 0;
    m_base78 = 0;
    m_base7c = 0;
    m_awoken80 = 0;
    m_awoken84 = 0;
    m_unknown0a8[0] = 0;
    m_unknown0a8[1] = 0;
    m_hp0bc = 0.0f;
    m_unknown0e0[0] = 0;
    m_unknown0e0[1] = 0;
    m_unknown0f4 = 0;
    m_unknown0f8 = 0;
    m_unknown114[0] = 0;
    m_unknown114[1] = 0;
    m_unknown114[2] = 0;
    m_unknown114[3] = 0;
    m_unknown114[4] = 0;
    m_unknown170 = 0;
    std::memset(m_unknown178, 0, sizeof(m_unknown178));
    std::memset(reinterpret_cast<unsigned char*>(this) + offsetof(MobStatsB0, m_partner300),
                0, sizeof(*this) - offsetof(MobStatsB0, m_partner300));
    m_factor054 = 1.0f;
    m_maxKi060 = 1.0f;
    m_factor074 = 1.0f;
    m_factor088 = 1.0f;
    m_factor08c = 1.0f;
    m_factor090 = 1.0f;
    m_factor094 = 1.0f;
    m_factor098 = 1.0f;
    m_factor09c = 1.0f;
    m_factor0a0 = 1.0f;
    m_factor0a4 = 1.0f;
    m_factor0b0 = 1.0f;
    m_factor0b4 = 1.0f;
    m_factor0b8 = 1.0f;
    m_factor0c0 = 1.0f;
    m_factor0c4 = 1.0f;
    m_factor0c8 = 1.0f;
    m_factor0cc = 1.0f;
    m_factor0d0 = 1.0f;
    m_factor0d4 = 1.0f;
    m_factor0d8 = 1.0f;
    m_factor0dc = 1.0f;
    m_factor0e8 = 1.0f;
    m_factor0ec = 1.0f;
    m_factor0f0 = 1.0f;
    m_factor0fc = 1.0f;
    m_factor100 = 1.0f;
    m_factor104 = 1.0f;
    m_factor108 = 1.0f;
    m_factor10c = 1.0f;
    m_factor110 = 1.0f;
    m_factor128 = 1.0f;
    m_factor12c = 1.0f;
    m_factor130 = 1.0f;
    m_factor134 = 1.0f;
    m_factor138 = 1.0f;
    m_factor13c = 1.0f;
    m_factor140 = 1.0f;
    m_factor144 = 1.0f;
    m_factor148 = 1.0f;
    m_factor14c = 1.0f;
    m_factor150 = 1.0f;
    m_factor154 = 1.0f;
    m_factor158 = 1.0f;
    m_factor15c = 1.0f;
    m_factor160 = 1.0f;
    m_factor164 = 1.0f;
    m_factor168 = 1.0f;
    m_factor16c = 1.0f;
    m_factor174 = 1.0f;
    m_factor2fc = 1.0f;
}

int MobStatsB0::IsRule7() {
    StatsQuestSys* quest = g_stats_quest_sys;
    if (quest != nullptr && quest->IsRule7()) {
        return 1;
    }
    return 0;
}

float MobStatsB0::Func117E00(int index, int isEcho) {
    float boost = GetBoostKind() == 2 ? g_stats_rate_holder->Get()->m_ratec8 : 1.0f;
    float rate = g_stats_battle_sys->GetPlayers()->GetDefenceRate(index, isEcho);
    return boost * m_factor098 * rate;
}

float MobStatsB0::Func17E80(int index) {
    float boost = GetBoostKind() == 1 ? g_stats_rate_holder->Get()->m_rateb4 : 1.0f;
    float rate = g_stats_battle_sys->GetPlayers()->GetAttackRate(index);
    return boost * m_factor088 * rate;
}

float MobStatsB0::Func117EF0() {
    return (GetBoostKind() == 2 ? g_stats_rate_holder->Get()->m_ratec4 : 1.0f) * m_factor0d4;
}

float MobStatsB0::Func117F40() {
    return (GetBoostKind() == 1 ? g_stats_rate_holder->Get()->m_rateb0 : 1.0f) * m_factor0d0;
}

float MobStatsB0::Func117F90(int index, int isEcho) {
    float boost = GetBoostKind() == 2 ? g_stats_rate_holder->Get()->m_ratecc : 1.0f;
    float rate = g_stats_battle_sys->GetPlayers()->GetDefenceRate(index, isEcho);
    return boost * m_factor09c * rate;
}

float MobStatsB0::Func18010(int index) {
    float boost = GetBoostKind() == 1 ? g_stats_rate_holder->Get()->m_rateb8 : 1.0f;
    float rate = g_stats_battle_sys->GetPlayers()->GetAttackRate(index);
    return boost * m_factor08c * rate;
}

float MobStatsB0::Func118080(int index, int slot, int isEcho) {
    StatsRateHolder* rates = g_stats_rate_holder;
    float leader = 1.0f;
    float boost = GetBoostKind() == 2 ? rates->Get()->m_rated0 : 1.0f;
    StatsBattleSys* sys = g_stats_battle_sys;
    float rate = sys->GetPlayers()->GetDefenceRate(index, isEcho);
    if (IsUltimateOfLeader(sys, index, slot)) {
        leader = rates->Get()->m_leader108;
    }
    return boost * m_factor0a0 * rate * leader;
}

float MobStatsB0::Func181B0(int index) {
    float boost = GetBoostKind() == 1 ? g_stats_rate_holder->Get()->m_ratebc : 1.0f;
    float rate = g_stats_battle_sys->GetPlayers()->GetAttackRate(index);
    return boost * m_factor090 * rate;
}

float MobStatsB0::Func118220(int index, int slot, int isEcho) {
    StatsRateHolder* rates = g_stats_rate_holder;
    float leader = 1.0f;
    float boost = GetBoostKind() == 2 ? rates->Get()->m_rated4 : 1.0f;
    StatsBattleSys* sys = g_stats_battle_sys;
    float rate = sys->GetPlayers()->GetDefenceRate(index, isEcho);
    if (IsUltimateOfLeader(sys, index, slot)) {
        leader = rates->Get()->m_leader108;
    }
    return boost * m_factor0a4 * rate * leader;
}

float MobStatsB0::Func18350(int index) {
    float boost = GetBoostKind() == 1 ? g_stats_rate_holder->Get()->m_ratec0 : 1.0f;
    float rate = g_stats_battle_sys->GetPlayers()->GetAttackRate(index);
    return boost * m_factor094 * rate;
}

Mob* MobStatsB0::GetPartner() {
    StatsBattleSys* sys = g_stats_battle_sys;
    if (sys == nullptr || static_cast<unsigned int>(m_partner300) > 13) {
        return nullptr;
    }
    return sys->GetMob(m_partner300);
}

int StatsQuestSys::GetLeader(int team) {
    if (IsGbb() && m_mode9f0 != nullptr) {
        return m_mode9f0->GetLeader(team);
    }
    return -1;
}

int MobStatsB0::HasPartner() {
    return m_partner300 >= 0;
}

void MobStatsB0::Func118450() {
    m_count070 = static_cast<int>(m_value068 * 0.01f);
    m_value068 = 100.0f;
}

void MobStatsB0::Func118470(int level, void* list, int keepLevel) {
    m_baseLevel48 = level;
    m_level04c = level;
    StatsPlayers* players = static_cast<StatsPlayers*>(list);
    if (players != nullptr && players->IsOnline(2) && !keepLevel) {
        int scaled = static_cast<int>(m_level04c * players->m_levelRate1b98);
        if (scaled <= 0) {
            scaled = 1;
        }
        m_level04c = scaled;
    }
}

void MobStatsB0::ClearBoost() {
    SetBoostKind(0);
}

} } }
