#include "Game/Quest/QuestStats.h"
#include "XG/Heap.h"

int xv2p_ProtectIsGbbMode();  // 0x140086cb0, not read

namespace XG {
namespace Game {
namespace Quest {

// GUESS: views of the casts and of the quest, as far as they are used here.
struct StatsCast {
    int GetPlayerIndex();  // 0x1407de420

    unsigned char m_unknown000[0x2dc];
    int m_kind2dc;
    unsigned char m_unknown2e0[0x18];
    unsigned int m_flags2f8;
    unsigned char m_unknown2fc[0x5c];
    int m_state358;
};
struct StatsCasts {
    StatsCast* sub_1407e33f0(int index);
};
struct StatsQuest {
    StatsCast* sub_14080e020(int player);
    int GetKind() const { return m_kinda0 >= 0x13 ? 0x12 : m_kinda0; }
    StatsCast* GetPlayerCast(int index);

    unsigned char m_unknown000[0xa0];
    int m_kinda0;
    unsigned char m_unknown0a4[0x8bc];
    StatsCasts* m_casts960;
};
extern StatsQuest* g_1415681b8;

int GetPlayerCount();      // 0x140815fa0
int sub_140817920();
int sub_140818a20(int player);  // whether the cast is a giant
int sub_140818ac0();

}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::StatsCast* QmlIdToEventCast(int id);  // 0x140814790

namespace XG {
namespace Game {
namespace Quest {

inline StatsCast* StatsQuest::GetPlayerCast(int index) {
    if (m_casts960 != nullptr && index >= 0 && index < GetPlayerCount()) {
        return m_casts960->sub_1407e33f0(index);
    }
    return nullptr;
}

// Whether something that `player` did counts now.
inline int CanCount(int player) {
    if (sub_140818ac0()) {
        return 0;
    }
    StatsCast* cast = QmlIdToEventCast(player);
    if (cast != nullptr && (cast->m_flags2f8 & 0x1000000)) {
        return 0;
    }
    return 1;
}

// Whether the figure plays on its own (GUESS: state 4 against 3).
inline int IsOwnState(int player) {
    int own = 0;
    if (g_1415681b8 != nullptr) {
        StatsCast* cast = g_1415681b8->sub_14080e020(player);
        if (cast != nullptr) {
            own = cast->m_state358 == 4;
        }
    }
    return own;
}

// ClearFlags50 and ClearFlags51 have this expanded, the others call GetSide.
__forceinline QuestStatsSide* QuestStats::GetSideInline(int player) {
    StatsQuest* quest = g_1415681b8;
    if (quest != nullptr) {
        StatsCast* cast = quest->sub_14080e020(player);
        if (cast != nullptr) {
            QuestStatsElemB4* phase = GetCurrentPhase();
            return cast->m_kind2dc == 1 ? &phase->m_side60 : &phase->m_others0c;
        }
    }
    return &m_noPhase1e8.m_others0c;
}

inline int QuestStats::FindFigure(int player) const {
    if (m_count50 != 0) {
        for (int i = 0; i < m_count50; ++i) {
            if (m_vec58[i].m_player00 >= 0 && player == m_vec58[i].m_player00) {
                return i;
            }
        }
    }
    return -1;
}

inline int QuestStats::HasFigure(int player) const {
    int index = FindFigure(player);
    return index >= 0 && index < m_count50;
}

QuestStats::QuestStats()
    : m_monitor(0), m_count30(0), m_vec38(0), m_count50(0), m_vec58(0), m_count70(0), m_unk74(0), m_vec78(0) {
    m_noMember144.Clear();
    m_noCounts184.Clear();
    m_noFigure1a4.Clear();
    m_noPhase1e8.Clear();
}

QuestStats::~QuestStats() {
    m_count30 = 0;
    m_vec38.clear();
    m_count50 = 0;
    m_vec58.clear();
    m_count70 = 0;
    m_unk74 = 0;
    m_vec78.clear();
    for (auto& slot : m_table.m_slots) {
        slot.m_counts[0] = 0;
        slot.m_counts[1] = 0;
        slot.m_counts[2] = 0;
    }
    std::vector<QuestStatsElem40>().swap(m_vec38);
    std::vector<QuestStatsElem44>().swap(m_vec58);
    std::vector<QuestStatsElemB4>().swap(m_vec78);
}

void QuestStats::SavePhase() {
    if (!xv2p_ProtectIsGbbMode()) {
        return;
    }
    StatsQuest* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    for (int i = 0; i < 14; ++i) {
        StatsCast* cast = quest->GetPlayerCast(i);
        if (cast != nullptr && (cast->m_state358 == 3 || cast->m_state358 == 4)) {
            if (HasFigure(cast->GetPlayerIndex())) {
                QuestStatsElem44* figure = GetFigure(cast->GetPlayerIndex());
                figure->m_total04 = figure->m_phase24;
            }
        }
    }
}

void QuestStats::AddGiantDamage(int target, int attacker, float damage) {
    if (xv2p_ProtectIsGbbMode() && sub_140818a20(target)) {
        AddGiantDamage20(attacker, damage);
        AddGiantDamage24(attacker, damage);
    }
}

void QuestStats::AddClashDamage28(int owner, int player, float damage) {
    if (!xv2p_ProtectIsGbbMode()) {
        return;
    }
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        float& sum = m_vec38[player].m_clashDamage28;
        sum += static_cast<float>(static_cast<int>(damage >= 0.0f ? damage + 0.9999999f : damage));
    }
}

void QuestStats::AddClashDamage2c(int owner, int player, float damage) {
    if (!xv2p_ProtectIsGbbMode()) {
        return;
    }
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        float& sum = m_vec38[player].m_clashDamage2c;
        sum += static_cast<float>(static_cast<int>(damage >= 0.0f ? damage + 0.9999999f : damage));
    }
}

void QuestStats::ClearFlags50() {
    QuestStatsSide* first = GetSideInline(0);
    QuestStatsSide* second = GetSideInline(6);
    first->m_flags50 = 0;
    second->m_flags50 = 0;
}

void QuestStats::ClearFlags51() {
    QuestStatsSide* first = GetSideInline(0);
    QuestStatsSide* second = GetSideInline(6);
    first->m_flag51 = 0;
    second->m_flag51 = 0;
}

// One more figure with counts of its own, once for each.
void QuestStats::AddFigure(int player) {
    if (player < 0) return;
    for (int i = 0; i < m_count50; ++i) {
        if (m_vec58[i].m_player00 >= 0 && player == m_vec58[i].m_player00) return;
    }
    m_count50++;
    QuestStatsElem44 figure;
    figure.m_player00 = player;
    m_vec58.push_back(figure);
}

// Begins a mission with this many members: only the defeats of the sides stay.
void QuestStats::SetMembers(int count) {
    if (count < 0) return;
    m_count30 = 0;
    m_vec38.clear();
    m_count50 = 0;
    m_vec58.clear();
    m_count70 = 0;
    m_unk74 = 0;
    m_vec78.clear();
    m_table.ClearSlots();
    m_count30 = count;
    m_vec38.reserve(count);
    for (int i = 0; i < count; ++i) {
        QuestStatsElem40 member;
        m_vec38.push_back(member);
    }
}

void QuestStats::AddPhase() {
    m_count70++;
    m_unk74++;
    m_vec78.push_back(QuestStatsElemB4());
}

QuestStatsElem40* QuestStats::GetPlayerStats(int player) {
    if (IsMember(player)) {
        MonitorLock lock(m_monitor);
        return &m_vec38[player];
    }
    return &m_noMember144;
}

QuestStatsElemB4* QuestStats::GetLastPhase() {
    return GetCurrentPhase();
}

int QuestStatsSlot0C::Get(int kind) {
    if (static_cast<unsigned int>(kind) <= 2) {
        return m_counts[kind];
    }
    return 0;
}

QuestStatsSlotTable* QuestStats::GetTable() {
    MonitorLock lock(m_monitor);
    return &m_table;
}

QuestStatsElemB4* QuestStats::GetPhase(int index) {
    {
        MonitorLock lock(m_monitor);
        if (index >= 0 && index < m_count70) {
            return &m_vec78[index];
        }
    }
    return &m_noPhase1e8;
}

int QuestStats::HasPlayer(int player) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        return 1;
    }
    return 0;
}

void QuestStats::SetCount04(int player, int count) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_count04 = count;
    }
}

void QuestStats::SetDefeats(int player, int count) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_defeats00 = count;
    }
}

void QuestStats::SetSlot(int slot, int unused, int kind, int value) {
    if (xv2p_ProtectIsGbbMode() && sub_140817920()) {
        StatsQuest* quest = g_1415681b8;
        if (quest != nullptr && quest->GetKind() == 0x10 && slot >= 0 && slot <= 13) {
            MonitorLock lock(m_monitor);
            m_table.m_slots.m_slots[slot].Set(kind, value);
        }
    }
}

void QuestStats::SetClashDamage28(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_clashDamage28 = value;
    }
}

void QuestStats::SetClashDamage2c(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_clashDamage2c = value;
    }
}

void QuestStats::SetHypnoFreed(int player, int count) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_hypnoFreed1c = count;
    }
}

void QuestStats::SetEnemyDefeats(int count) {
    if (xv2p_ProtectIsGbbMode()) {
        MonitorLock lock(m_monitor);
        m_table.m_enemyDefeats98 = count;
    }
}

void QuestStats::SetGiantDamage20(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_giantDamage20 = value;
    }
}

void QuestStats::SetAttaches(int player, short count) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_attaches3c = count;
    }
}

void QuestStats::SetGiantDamage24(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_giantDamage24 = value;
    }
}

void QuestStats::SetStamina(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_stamina08 = value;
    }
}

void QuestStats::SetSum30(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_sum30 = value;
    }
}

void QuestStats::AddCount04(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_count04++;
    }
}

void QuestStats::AddEnemyDefeat() {
    if (xv2p_ProtectIsGbbMode() && CanCount(-1)) {
        MonitorLock lock(m_monitor);
        m_table.m_enemyDefeats90++;
        m_table.m_enemyDefeats98++;
    }
}

void QuestStats::AddDefeat(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_defeats00++;
    }
}

void QuestStats::AddAllyDefeat() {
    if (xv2p_ProtectIsGbbMode() && CanCount(-1)) {
        MonitorLock lock(m_monitor);
        m_table.m_allyDefeats94++;
    }
}

void QuestStats::AddSlot(int slot, int unused, int kind) {
    if (xv2p_ProtectIsGbbMode() && sub_140817920() && CanCount(-1)) {
        StatsQuest* quest = g_1415681b8;
        if (quest != nullptr && quest->GetKind() == 0x10 && slot >= 0 && slot <= 13) {
            MonitorLock lock(m_monitor);
            m_table.m_slots.m_slots[slot].Add(kind);
        }
    }
}

void QuestStats::AddHypnotized(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_hypnotized14++;
    }
}

void QuestStats::AddHypnoEnd(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_hypnoEnds18++;
    }
}

void QuestStats::AddHypnoFreed(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_hypnoFreed1c++;
    }
}

void QuestStats::AddHypnoStart(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_hypnoStarts10++;
    }
}

void QuestStats::AddGiantDamage20(int player, float damage) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_giantDamage20 += damage;
    }
}

void QuestStats::AddAttach(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_attaches3c++;
    }
}

void QuestStats::AddGiantDamage24(int player, float damage) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_giantDamage24 += damage;
    }
}

void QuestStats::AddRegenerate(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_regenerates0c++;
    }
}

void QuestStats::AddStamina(int player, float stamina) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_stamina08 += stamina;
    }
}

void QuestStats::AddCount34(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_count34++;
    }
}

void QuestStats::AddCount38(int player) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_count38++;
    }
}

void QuestStats::AddSum30(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && CanCount(player) && IsMember(player)) {
        MonitorLock lock(m_monitor);
        m_vec38[player].m_sum30 += value;
    }
}

void QuestStats::BeginPhase() {
    if (xv2p_ProtectIsGbbMode()) {
        StatsQuest* quest = g_1415681b8;
        if (quest != nullptr) {
            QuestStatsElemB4* phase = GetCurrentPhase();
            phase->Clear();
            for (int i = 0; i < 14; ++i) {
                StatsCast* cast = quest->GetPlayerCast(i);
                if (cast != nullptr && (cast->m_state358 == 3 || cast->m_state358 == 4)) {
                    if (HasFigure(cast->GetPlayerIndex())) {
                        QuestStatsElem44* figure = GetFigure(cast->GetPlayerIndex());
                        figure->m_phase24.Clear();
                    }
                }
            }
        }
    }
}

void QuestStats::SetUnk74() {
    if (xv2p_ProtectIsGbbMode()) {
        m_unk74 = 1;
    }
}

void QuestStats::Clear() {
    m_count30 = 0;
    m_vec38.clear();
    m_count50 = 0;
    m_vec58.clear();
    m_count70 = 0;
    m_unk74 = 0;
    m_vec78.clear();
    m_table.ClearSlots();
}

void QuestStats::AddFigure38(int player) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        GetSide(player)->m_count38++;
    }
}

void QuestStats::AddFigure53(int player, int kind) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        int own = IsOwnState(player);
        MonitorLock lock(m_monitor);
        QuestStatsSide* side = GetSide(player);
        QuestStatsCounts* counts = GetCounts(player, 1);
        switch (kind) {
        case 1:
            counts->m_kinds08[0]++;
            if (own) {
                side->m_kinds18[0]++;
            } else {
                side->m_kinds18[1]++;
            }
            break;
        case 2:
            counts->m_kinds08[1]++;
            if (own) {
                side->m_kinds20[0]++;
            } else {
                side->m_kinds20[1]++;
            }
            break;
        }
    }
}

void QuestStats::AddFigureEnd(int player) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        QuestStatsSide* side = GetSide(player);
        QuestStatsCounts* counts = GetCounts(player, 1);
        side->m_ends40++;
        counts->m_ends1c++;
    }
}

void QuestStats::AddFigure44(int player, int unused) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        int own = IsOwnState(player);
        MonitorLock lock(m_monitor);
        QuestStatsSide* side = GetSide(player);
        QuestStatsCounts* counts = GetCounts(player, 1);
        counts->m_count00++;
        if (own) {
            side->m_counts00[0]++;
        } else {
            side->m_counts00[1]++;
        }
    }
}

void QuestStats::AddFigure46(int player, int kind) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        int own = IsOwnState(player);
        MonitorLock lock(m_monitor);
        QuestStatsSide* side = GetSide(player);
        QuestStatsCounts* counts = GetCounts(player, 1);
        switch (kind) {
        case 1:
            counts->m_kinds10[0]++;
            if (own) {
                side->m_kinds28[0]++;
            } else {
                side->m_kinds28[1]++;
            }
            break;
        case 2:
            counts->m_kinds10[1]++;
            if (own) {
                side->m_kinds30[0]++;
            } else {
                side->m_kinds30[1]++;
            }
            break;
        }
        counts->m_count04++;
        if (own) {
            side->m_counts08[0]++;
        } else {
            side->m_counts08[1]++;
        }
        if (counts->m_count00 < 1) {
            if (own) {
                side->m_firsts10[0]++;
            } else {
                side->m_firsts10[1]++;
            }
        }
    }
}

void QuestStats::SetFigureBit(int player, int number) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        GetSide(player)->m_bits44 |= 1u << (number - 1);
    }
}

void QuestStats::SetFigureValue(int player, float value) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        QuestStatsSide* side = GetSide(player);
        side->m_count48++;
        side->m_value4c = value;
    }
}

void QuestStats::AddFigureFlags(int player, unsigned char flags) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        GetSide(player)->m_flags50 |= flags;
    }
}

void QuestStats::AddFigureStart(int player) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        QuestStatsSide* side = GetSide(player);
        QuestStatsCounts* counts = GetCounts(player, 1);
        side->m_starts3c++;
        counts->m_starts18++;
    }
}

void QuestStats::SetFigureFlag52(int player, unsigned char flag) {
    if (xv2p_ProtectIsGbbMode() && HasFigure(player)) {
        MonitorLock lock(m_monitor);
        GetSide(player)->m_flag52 = flag;
    }
}

void QuestStats::AddPhaseResult(int unused, int result) {
    MonitorLock lock(m_monitor);
    QuestStatsElemB4* phase = GetCurrentPhase();
    phase->m_count00++;
    if (result) {
        phase->m_count04++;
    } else {
        phase->m_count08++;
    }
}

QuestStatsElemB4* QuestStats::GetCurrentPhase() {
    if (m_count70 <= 0) {
        return &m_noPhase1e8;
    }
    MonitorLock lock(m_monitor);
    return FindPhase(m_count70 - 1);
}

QuestStatsSide* QuestStats::GetSide(int player) {
    return GetSideInline(player);
}

QuestStatsCounts* QuestStats::GetCounts(int player, int phase) {
    if (!HasFigure(player)) {
        return &m_noCounts184;
    }
    MonitorLock lock(m_monitor);
    for (int i = 0; i < m_count50; ++i) {
        if (m_vec58[i].m_player00 >= 0 && player == m_vec58[i].m_player00) {
            return phase ? &m_vec58[i].m_phase24 : &m_vec58[i].m_total04;
        }
    }
    return &m_noCounts184;
}

QuestStatsElem44* QuestStats::GetFigure(int player) {
    if (!HasFigure(player)) {
        return &m_noFigure1a4;
    }
    MonitorLock lock(m_monitor);
    for (int i = 0; i < m_count50; ++i) {
        if (m_vec58[i].m_player00 >= 0 && player == m_vec58[i].m_player00) {
            return &m_vec58[i];
        }
    }
    return &m_noFigure1a4;
}

QuestStatsElemB4* QuestStats::FindPhase(int index) {
    MonitorLock lock(m_monitor);
    return index >= 0 && index < m_count70 ? &m_vec78[index] : &m_noPhase1e8;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
