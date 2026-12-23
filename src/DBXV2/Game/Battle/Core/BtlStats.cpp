// XG::Game::Battle::Core::BtlStats, the statistics of a battle.
#include "Game/Battle/Core/BtlStats.h"

#include <algorithm>
#include <cstring>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/System/UserLog.h"

namespace XG { namespace Game { namespace Battle { namespace Core {

struct BtlStatsPlayers {
    int GetLocalIndex();  // nt_training_qol_140092050
};
struct BtlStatsSystem {
    int Func155F70();     // 0x140155f70
    BtlStatsPlayers* GetPlayers() { return reinterpret_cast<BtlStatsPlayers*>(reinterpret_cast<unsigned char*>(this) + 0x7c); }
};
struct BtlStatsSession {
    int GetMode();        // folded, 0x1402da3a0
};
struct BtlStatsOnline {
    BtlStatsSession* GetSession();  // sub_140828ce0
};
extern BtlStatsSystem* g_btl_stats_system;   // dat_1415681c0
extern BtlStatsOnline* g_btl_stats_online;   // dat_141568310
Mob* BtlStatsGetMob(int index);              // sub_1402799e0, null when it is not in the battle
void BtlStatsFunc175460(int index, int arg);  // sub_140175460

static __forceinline unsigned int IsLoggedMode(int mode) {
    switch (mode) {
    case 9:
    case 10:
    case 13:
    case 17:
        return 1;
    }
    return 0;
}

static __forceinline float MaxOf(float a, float b) {
    return a < b ? b : a;
}

// Tells the user log what the local player did.
__forceinline void BtlStats::Log(int index, int action, __int64 value) {
    if (index == g_btl_stats_system->GetPlayers()->GetLocalIndex()) {
        System::UserLog::Send(12, action, IsLoggedMode(g_btl_stats_online->GetSession()->GetMode()), value);
    }
}

inline void BtlStatsRecord::SkillCounts::Clear() {
    m_super00 = 0;
    m_ultimate04 = 0;
    m_evasive08 = 0;
    m_kinds0c[0] = 0;
    m_kinds0c[1] = 0;
    m_kinds0c[2] = 0;
    m_kinds0c[3] = 0;
    m_kinds0c[4] = 0;
}

inline void BtlStatsRecord::RaidCounts::Clear() {
    m_keys00.clear();
    m_values40[0] = 0;
    m_values40[1] = 0;
    m_values40[2] = 0;
    m_values40[3] = 0;
    m_values40[4] = 0;
    m_values40[5] = 0;
    m_values40[6] = 0;
    m_values40[7] = 0;
    m_values40[8] = 0;
    m_values40[9] = 0;
    m_values40[10] = 0;
    m_values40[11] = 0;
    m_values40[12] = 0;
}

__forceinline void BtlStatsRecord::ResetInline() {
    std::memset(m_slots000, 0, sizeof(m_slots000));
    std::memset(m_kinds414, 0, sizeof(m_kinds414));
    m_skills7bc.Clear();
    m_totalUses7b4 = 0;
    m_totalHits7b8 = 0;
    std::memset(m_defeated7dc, 0, sizeof(m_defeated7dc));
    std::memset(m_defeated814, 0, sizeof(m_defeated814));
    std::memset(m_defeated84c, 0, sizeof(m_defeated84c));
    std::memset(m_defeated97c, 0, sizeof(m_defeated97c));
    std::memset(m_defeats884, 0, sizeof(m_defeats884));
    m_defeatCount890 = 0;
    m_justGuards894 = 0;
    m_count898 = 0;
    m_count89c = 0;
    m_items8a0 = 0;
    m_guardBreaks8a4 = 0;
    m_guardsBroken8a8 = 0;
    m_damage8ac = 0.0f;
    m_maxDamage8b0 = 0.0f;
    m_shots8b4 = 0;
    m_count8b8 = 0;
    m_count8bc = 0;
    m_count8c0 = 0;
    m_count8c4 = 0;
    m_count8c8 = 0;
    m_count8cc = 0;
    m_count8d0 = 0;
    m_count8d4 = 0;
    m_count8d8 = 0;
    m_count8dc = 0;
    m_count8e0 = 0;
    m_form8e4 = -1;
    m_count8e8 = 0;
    m_flag8ec = 1;
    m_count8f0 = 0;
    m_count8f4 = 0;
    m_count8f8 = 0;
    m_count8fc = 0;
    m_count900 = 0;
    m_count904 = 0;
    m_super908[0] = 0;
    m_super908[1] = 0;
    m_super908[2] = 0;
    m_super908[3] = 0;
    m_ultimate918[0] = 0;
    m_ultimate918[1] = 0;
    m_evasive920 = 0;
    m_awoken924 = 0;
    m_types928[0] = 0;
    m_types928[1] = 0;
    m_types928[2] = 0;
    m_types928[3] = 0;
    m_types928[4] = 0;
    m_guards93c = 0;
    m_guards940 = 0;
    m_wakeups944 = 0;
    m_wakeups948 = 0;
    m_stamina94c = 0.0f;
    m_seconds950 = 0.0f;
    m_specials954 = 0;
    m_count958 = 0;
    m_maxCombo95c = 0;
    m_charged960[0] = 0;
    m_charged960[1] = 0;
    m_charged960[2] = 0;
    m_charged960[3] = 0;
    m_charged960[4] = 0;
    m_charged960[5] = 0;
    m_charged960[6] = 0;
    m_items9c8.clear();
    for (int i = 0; i < kSkillTypes; ++i) {
        m_usedSkills9d8[i].clear();
    }
    m_lastKindb58 = -1;
    m_lastSkillb5c = -1;
    m_raidb60.Clear();
}

// 0x140175d10
BtlStats::BtlStats() {
    Reset();
}

// 0x140176fb0
int BtlStatsRecord::GetDefeats(int kind) {
    return static_cast<unsigned int>(kind) <= 2 ? m_defeats884[kind] : 0;
}

// 0x140176fd0
void BtlStatsRecord::GetCombination(int index, Combination* out) {
    if (index < 0 || static_cast<int>(m_combinations9b8.size()) <= index) {
        return;
    }
    std::list<Combination>::iterator it = m_combinations9b8.begin();
    for (int i = 0; i < static_cast<int>(m_combinations9b8.size()) && it != m_combinations9b8.end(); ++i, ++it) {
        if (i == index) {
            out->m_owner00.m_chara04 = it->m_owner00.m_chara04;
            out->m_owner00.m_costume08 = it->m_owner00.m_costume08;
            out->m_owner00.m_isLocal00 = it->m_owner00.m_isLocal00;
            out->m_partner0c.m_chara04 = it->m_partner0c.m_chara04;
            out->m_partner0c.m_costume08 = it->m_partner0c.m_costume08;
            out->m_partner0c.m_isLocal00 = it->m_partner0c.m_isLocal00;
            out->m_chara18 = it->m_chara18;
            return;
        }
    }
}

// 0x140177040
int BtlStatsRecord::GetCombinationCount() {
    return static_cast<int>(m_combinations9b8.size());
}

// 0x140177050
BtlStatsRecord* BtlStats::GetRecord(int index) {
    XG::MonitorLock lock(m_monitor08);
    return &m_records30[static_cast<unsigned int>(index) <= 13 ? index : 0];
}

// 0x1401770b0
int BtlStatsRecord::GetHits(int kind, int index) {
    if (index == -1) {
        int hits = 0;
        for (int i = 0; i < kMobs; ++i) {
            hits += GetHits(kind, i);
        }
        return hits;
    }
    if (static_cast<unsigned int>(index) > 13) {
        return 0;
    }
    if (kind == BTL_STATS_ALL) {
        return m_kinds414[0].m_hits04[index] + m_kinds414[1].m_hits04[index] + m_kinds414[2].m_hits04[index] +
               m_kinds414[3].m_hits04[index] + m_kinds414[4].m_hits04[index] + m_kinds414[5].m_hits04[index] +
               m_kinds414[6].m_hits04[index] + m_kinds414[7].m_hits04[index];
    }
    return m_kinds414[kind].m_hits04[index];
}

// 0x140177190
int BtlStatsRecord::GetSkillOf(int kind) {
    return m_lastKindb58 != kind ? -1 : m_lastSkillb5c;
}

// 0x1401771b0
void BtlStatsRecord::GetSkills(int type, std::unordered_map<int, int>* out) {
    *out = m_usedSkills9d8[type];
}

// 0x1401771d0
int BtlStats::GetKind(const void* data) {
    const BcmEntry* entry = static_cast<const BcmEntry*>(data);
    if (entry != nullptr) {
        switch (*reinterpret_cast<const int*>(static_cast<const unsigned char*>(data) + 0x4c)) {
        case 0:
            return 0;
        case 1:
            if (entry->m_buttonMask08 == 1) {
                return 1;
            }
            if (entry->m_buttonMask08 == 2) {
                return 2;
            }
            break;
        case 2:
            return 4;
        case 3:
        case 4:
        case 6:
        case 11:
            return 5;
        case 5:
            return 3;
        }
    }
    return 0;
}

// 0x140177250
int BtlStatsRecord::GetItemCount(int id) {
    for (std::list<std::pair<int, int> >::iterator it = m_items9c8.begin(); it != m_items9c8.end(); ++it) {
        if (it->first == id) {
            return it->second;
        }
    }
    return 0;
}

// 0x140177280
int BtlStatsRecord::GetSkillUses(int index, int kind, int id) {
    int uses = 0;
    Mob* mob = BtlStatsGetMob(index);
    if (mob == nullptr) {
        return 0;
    }
    {
        for (int slot = 0; slot < kSlots; ++slot) {
            const MobStatsB0::SkillData* skill = mob->GetStats().GetSkills()[slot].m_data00;
            if (skill == nullptr || static_cast<short>(skill->m_id0a) != id) {
                continue;
            }
            switch (slot) {
            case 0:
                if (kind == 0) {
                    uses += m_super908[0];
                }
                break;
            case 1:
                if (kind == 0) {
                    uses += m_super908[1];
                }
                break;
            case 2:
                if (kind == 0) {
                    uses += m_super908[2];
                }
                break;
            case 3:
                if (kind == 0) {
                    uses += m_super908[3];
                }
                break;
            case 4:
                if (kind == 1) {
                    uses += m_ultimate918[0];
                }
                break;
            case 5:
                if (kind == 1) {
                    uses += m_ultimate918[1];
                }
                break;
            case 6:
                if (kind == 2) {
                    uses += m_evasive920;
                }
                break;
            case 8:
                if (kind == 5) {
                    uses += m_awoken924;
                }
                break;
            }
        }
    }
    return uses;
}

// 0x1401773a0
void BtlStats::AddCharged(int index, int slot) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    Mob* mob = BtlStatsGetMob(index);
    if (mob != nullptr) {
        switch (mob->GetSkillKind(slot)) {
        case 2:
        case 3:
        case 4:
            return;
        }
    }
    switch (slot) {
    case 0:
        ++m_records30[index].m_charged960[0];
        break;
    case 1:
        ++m_records30[index].m_charged960[1];
        break;
    case 2:
        ++m_records30[index].m_charged960[2];
        break;
    case 3:
        ++m_records30[index].m_charged960[3];
        break;
    case 4:
        ++m_records30[index].m_charged960[4];
        break;
    case 5:
        ++m_records30[index].m_charged960[5];
        break;
    case 6:
        ++m_records30[index].m_charged960[6];
        break;
    }
    ++m_records30[index].m_count958;
    Log(index, 0x20, slot);
}

// 0x140177530
void BtlStats::Add8DC(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count8dc;
    Log(index, 0x12, 0);
}

// 0x1401775f0
void BtlStats::Add900(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count900;
    Log(index, 0x17, 0);
}

// 0x1401776b0
void BtlStats::Add8E8(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count8e8;
    Log(index, 0x15, 0);
}

// 0x140177770
void BtlStats::AddRaidBAC(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_raidb60.m_values40[3];
}

// 0x1401777d0
void BtlStats::Swap(int index1, int index2) {
    BtlStatsRecord record;
    record = m_records30[index1];
    m_records30[index1] = m_records30[index2];
    m_records30[index2] = record;
}

// 0x1401778d0
void BtlStats::AddRaidBA0(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_raidb60.m_values40[0];
}

// 0x140177930
void BtlStats::AddCombination(int index, int owner, int partner, int chara) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    Mob* mob1 = BtlStatsGetMob(owner);
    Mob* mob2 = BtlStatsGetMob(partner);
    if (mob1 == nullptr || mob2 == nullptr) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    BtlStatsRecord::Combination combination(
        mob1->IsLocalPlayer(), mob1->GetStats().m_model0c, mob1->GetStats().m_value10,
        mob2->IsLocalPlayer(), mob2->GetStats().m_model0c, mob2->GetStats().m_value10, chara);
    m_records30[index].m_combinations9b8.push_back(combination);
}

// 0x140177a90
void BtlStats::SetCombo(int index, int combo) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    if (m_records30[index].m_maxCombo95c < combo) {
        m_records30[index].m_maxCombo95c = combo;
    }
}

// 0x140177b00
void BtlStats::AddSkillType(int index, int type) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    switch (type) {
    case 0:
        ++m_records30[index].m_types928[0];
        break;
    case 1:
        ++m_records30[index].m_types928[1];
        break;
    case 2:
        ++m_records30[index].m_types928[2];
        break;
    case 3:
        ++m_records30[index].m_types928[3];
        break;
    case 4:
        ++m_records30[index].m_types928[4];
        break;
    }
    Log(index, 0x1a, type);
}

// 0x140177c30
void BtlStats::SetLastSkill(int index, int kind, int skill) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_lastKindb58 = kind;
    m_records30[index].m_lastSkillb5c = skill;
}

// 0x140177cb0
void BtlStats::AddUsedSkill(int index, int type, int skill) {
    if (static_cast<unsigned int>(index) > 13 || static_cast<unsigned int>(type) > 5) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    std::unordered_map<int, int>& skills = m_records30[index].m_usedSkills9d8[type];
    std::unordered_map<int, int>::iterator it = skills.find(skill);
    if (it == skills.end()) {
        skills.insert(std::unordered_map<int, int>::value_type(skill, 1));
    } else {
        ++it->second;
    }
}

// 0x140177d90
void BtlStats::AddSkillUse(int index, int slot) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    switch (slot) {
    case 0:
        ++m_records30[index].m_super908[0];
        break;
    case 1:
        ++m_records30[index].m_super908[1];
        break;
    case 2:
        ++m_records30[index].m_super908[2];
        break;
    case 3:
        ++m_records30[index].m_super908[3];
        break;
    case 4:
        ++m_records30[index].m_ultimate918[0];
        break;
    case 5:
        ++m_records30[index].m_ultimate918[1];
        break;
    case 6:
        ++m_records30[index].m_evasive920;
        break;
    case 8:
        ++m_records30[index].m_awoken924;
        break;
    }
    Log(index, 0x19, slot);
}

// 0x140177f10
void BtlStats::Clear8EC(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_flag8ec = 0;
    Log(index, 0x16, 0);
}

// 0x140177fd0
void BtlStats::AddDefeat(int index, int kind, int by) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_defeatCount890;
    if (static_cast<unsigned int>(by) <= 13) {
        ++m_records30[by].m_defeated7dc[index];
        if (static_cast<unsigned int>(kind) <= 2) {
            ++m_records30[by].m_defeats884[kind];
        }
        Mob* mob = BtlStatsGetMob(index);
        if (mob != nullptr) {
            switch (mob->m_value1f10) {
            case 0:
                ++m_records30[by].m_defeated814[index];
                break;
            case 1:
                ++m_records30[by].m_defeated84c[index];
                break;
            }
            if (g_btl_stats_system->Func155F70()) {
                Mob* other = BtlStatsGetMob(by);
                if (other != nullptr && other->GetFormKind() == 28 && index < 6) {
                    ++m_records30[by].m_defeated97c[index];
                }
            }
        }
    }
    Log(index, 0, by);
}

// 0x140178130
void BtlStats::Set8C0(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_count8c0 = 1;
    Log(index, 0xc, 0);
}

// 0x1401781f0
void BtlStats::Set8CC(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_count8cc = 1;
    Log(index, 0xf, 0);
}

// 0x1401782b0
void BtlStats::SetForm(int index, int form) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_form8e4 = form;
    Log(index, 0x14, form);
}

// 0x140178370
void BtlStats::Set8C4(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_count8c4 = 1;
    Log(index, 0xd, 0);
}

// 0x140178430
void BtlStats::Set8C8(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_count8c8 = 1;
    Log(index, 0xe, 0);
}

// 0x1401784f0
void BtlStats::Set8D0(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_count8d0 = 1;
    Log(index, 0x10, 0);
}

// 0x1401785b0
void BtlStats::CountSkills(int index, Mob* mob) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    BtlStatsRecord::SkillCounts& counts = m_records30[index].m_skills7bc;
    counts.Clear();
    for (int slot = 0; slot < BtlStatsRecord::kSlots; ++slot) {
        const MobStatsB0::SkillData* skill = mob->GetStats().GetSkills()[slot].m_data00;
        if (skill == nullptr) {
            continue;
        }
        switch (skill->GetKind()) {
        case 0:
            ++counts.m_super00;
            break;
        case 1:
            ++counts.m_ultimate04;
            break;
        case 2:
            ++counts.m_evasive08;
            break;
        default:
            continue;
        }
        switch (static_cast<short>(skill->m_kind36)) {
        case 0:
            ++counts.m_kinds0c[0];
            break;
        case 1:
            ++counts.m_kinds0c[1];
            break;
        case 2:
            ++counts.m_kinds0c[2];
            break;
        case 3:
            ++counts.m_kinds0c[3];
            break;
        case 4:
            ++counts.m_kinds0c[4];
            break;
        }
    }
}

// 0x1401786f0
void BtlStats::AddGuardBreak(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_guardBreaks8a4;
    Log(index, 7, 0);
}

// 0x1401787b0
void BtlStats::AddGuardBroken(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_guardsBroken8a8;
}

// 0x140178810
void BtlStats::AddGuard940(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_guards940;
    BtlStatsFunc175460(index, 0);
}

// 0x140178880
void BtlStats::AddGuard(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_guards93c;
    Log(index, 0x1b, 0);
}

// 0x140178940
void BtlStats::AddDamage(int index, float damage) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_damage8ac += damage;
    Log(index, 8, 0);
}

// 0x140178a10
void BtlStats::AddItem(int index, int id) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    std::list<std::pair<int, int> >& items = m_records30[index].m_items9c8;
    for (std::list<std::pair<int, int> >::iterator it = items.begin(); it != items.end(); ++it) {
        if (it->first == id) {
            ++it->second;
            return;
        }
    }
    items.push_back(std::pair<int, int>(id, 1));
}

// 0x140178b10
void BtlStats::AddItemUse(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    Log(index, 6, 0);
    ++m_records30[index].m_items8a0;
}

// 0x140178bc0
void BtlStats::Add8D4(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count8d4;
    Log(index, 0x11, 0);
}

// 0x140178c80
void BtlStats::AddJustGuard(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_justGuards894;
    ++m_records30[index].m_guards940;
    Log(index, 3, 0);
    Log(index, 0x1c, 0);
}

// 0x140178d90
void BtlStats::AddRaidBA8(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_raidb60.m_values40[2];
}

// 0x140178df0
void BtlStats::SetMaxDamage(int index, float damage) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_maxDamage8b0 = std::max(m_records30[index].m_maxDamage8b0, damage);
}

// 0x140178e70
void BtlStats::AddRaidBB0(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_raidb60.m_values40[4];
}

// 0x140178ed0
void BtlStats::AddRaidKey(int index, int key) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    std::unordered_map<int, int>& keys = m_records30[index].m_raidb60.m_keys00;
    if (keys.find(key) == keys.end()) {
        keys.insert(std::unordered_map<int, int>::value_type(key, 1));
    }
}

// 0x140179000
void BtlStats::AddRaidBA4(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_raidb60.m_values40[1];
}

// 0x140179060
void BtlStats::AddRaidBBC(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[7] += value;
}

// 0x1401790d0
void BtlStats::AddRaidBC0(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[8] += value;
}

// 0x140179140
void BtlStats::AddRaidBB4(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[5] += value;
}

// 0x1401791b0
void BtlStats::AddRaidBB8(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[6] += value;
}

// 0x140179220
void BtlStats::AddRaidBCC(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[11] += value;
}

// 0x140179290
void BtlStats::AddRaidBD0(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[12] += value;
}

// 0x140179300
void BtlStats::AddRaidBC8(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[10] += value;
}

// 0x140179370
void BtlStats::AddRaidBC4(int index, int value) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_raidb60.m_values40[9] += value;
}

// 0x1401793e0
void BtlStats::AddWakeup944(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_wakeups944;
    Log(index, 0x1d, 0);
}

// 0x1401794a0
void BtlStats::AddWakeup948(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_wakeups948;
    Log(index, 0x1e, 0);
}

// 0x140179560
void BtlStats::AddStamina(int index, float stamina) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_stamina94c += stamina;
}

// 0x1401795d0
void BtlStats::Add8B8(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count8b8;
    ++m_records30[index].m_count958;
    Log(index, 0xa, 0);
}

// 0x140179690
void BtlStats::Add8BC(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count8bc;
    Log(index, 0xb, 0);
}

// 0x140179750
void BtlStats::AddShot(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_shots8b4;
    Log(index, 9, 0);
}

// 0x140179810
int BtlStats::AddHit(int index, int target, int kind, int slot, unsigned short id) {
    if (static_cast<unsigned int>(index) > 13) {
        return 0;
    }
    if (static_cast<unsigned int>(target) > 13) {
        return 0;
    }
    XG::MonitorLock lock(m_monitor08);
    Mob* mob = BtlStatsGetMob(index);
    if (mob != nullptr) {
        switch (mob->GetLevel()) {
        case 0x1b9:
        case 0x1be:
            ++m_records30[index].m_count8f4;
            break;
        case 0x1cc:
        case 0x1cd:
            ++m_records30[index].m_count8fc;
            break;
        }
    }
    if (kind >= 4 && kind <= 6 && slot == -1) {
        return 0;
    }
    BtlStatsRecord* record = &m_records30[index];
    int slotCounts;
    int kindCounts = 0;
    if (slot == 6) {
        kind = 6;
    }
    if (record->m_kinds414[kind].m_lastId3c[target] == 0 || record->m_kinds414[kind].m_lastId3c[target] != id) {
        ++record->m_kinds414[kind].m_hits04[target];
        kindCounts = 1;
    }
    record->m_kinds414[kind].m_lastId3c[target] = id;
    if (slot != -1) {
        slotCounts = 0;
        if (record->m_slots000[slot].m_lastId3c[target] == 0 || record->m_slots000[slot].m_lastId3c[target] != id) {
            ++record->m_slots000[slot].m_hits04[target];
            slotCounts = 1;
        }
        record->m_slots000[slot].m_lastId3c[target] = id;
    } else {
        slotCounts = 1;
    }
    if (kindCounts == 0 && slotCounts == 0) {
        return 0;
    }
    Log(index, 2, kind);
    return 1;
}

// 0x1401799d0
int BtlStats::AddAttack(int index, int kind, int slot) {
    if (static_cast<unsigned int>(index) > 13) {
        return 0;
    }
    XG::MonitorLock lock(m_monitor08);
    Mob* mob = BtlStatsGetMob(index);
    if (mob != nullptr) {
        switch (mob->GetLevel()) {
        case 0x168:
            ++m_records30[index].m_count8d8;
            break;
        case 0x1b8:
            ++m_records30[index].m_count8f0;
            break;
        case 0x1cc:
        case 0x1cd:
            ++m_records30[index].m_count8f8;
            break;
        }
    }
    if (kind >= 4 && kind <= 6 && slot == -1) {
        return 0;
    }
    if (slot == 6) {
        kind = 6;
    } else if (slot == 8) {
        kind = 7;
    }
    BtlStatsRecord* record = &m_records30[index];
    if (kind != BTL_STATS_ALL) {
        ++record->m_kinds414[kind].m_uses00;
    }
    if (slot != -1) {
        ++record->m_slots000[slot].m_uses00;
    }
    Log(index, 1, kind);
    return 1;
}

// 0x140179b50
void BtlStats::AddSeconds(int index, float seconds) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    m_records30[index].m_seconds950 += seconds;
    Log(index, 0x1f, static_cast<int>(seconds));
}

// 0x140179c30
void BtlStats::Add904(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count904;
    Log(index, 0x18, 0);
}

// 0x140179cf0
void BtlStats::Add8E0(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return;
    }
    XG::MonitorLock lock(m_monitor08);
    ++m_records30[index].m_count8e0;
    Log(index, 0x13, 0);
}

// 0x140179db0
int BtlStats::Add89C(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return 0;
    }
    XG::MonitorLock lock(m_monitor08);
    Mob* mob = BtlStatsGetMob(index);
    if (mob == nullptr || (mob->m_flags64 & 0x10) == 0) {
        return 0;
    }
    ++m_records30[index].m_count89c;
    Log(index, 5, 0);
    return 1;
}

// 0x140179e90
int BtlStats::Add898(int index) {
    if (static_cast<unsigned int>(index) > 13) {
        return 0;
    }
    XG::MonitorLock lock(m_monitor08);
    Mob* mob = BtlStatsGetMob(index);
    if (mob == nullptr || (mob->m_flags64 & 0x10) == 0) {
        return 0;
    }
    ++m_records30[index].m_count898;
    Log(index, 4, 0);
    return 1;
}

// 0x140179f70
void BtlStats::UpdateTotals() {
    for (int i = 0; i < kMobs; ++i) {
        BtlStatsGetMob(i);
        m_records30[i].m_totalUses7b4 = m_records30[i].m_kinds414[0].m_uses00 + m_records30[i].m_kinds414[1].m_uses00 + m_records30[i].m_kinds414[2].m_uses00 +
                                m_records30[i].m_kinds414[3].m_uses00 + m_records30[i].m_kinds414[4].m_uses00 + m_records30[i].m_kinds414[5].m_uses00 +
                                m_records30[i].m_kinds414[6].m_uses00 + m_records30[i].m_kinds414[7].m_uses00;
        int hits = 0;
        for (int j = 0; j < kMobs; ++j) {
            hits += m_records30[i].GetHits(BTL_STATS_ALL, j);
        }
        m_records30[i].m_specials954 = m_records30[i].m_types928[1] + m_records30[i].m_types928[0] + m_records30[i].m_count904 + m_records30[i].m_count900 + m_records30[i].m_shots8b4;
        m_records30[i].m_totalHits7b8 = hits;
    }
}

// 0x14017a050
void BtlStatsRecord::Reset() {
    ResetInline();
}

// 0x14017a2d0
void BtlStats::Reset() {
    for (int i = 0; i < kMobs; ++i) {
        m_records30[i].ResetInline();
        m_recordsa600[i].Reset();
    }
}

} } } }  // namespace XG::Game::Battle::Core
