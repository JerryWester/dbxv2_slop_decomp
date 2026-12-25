#include <algorithm>
#include "Game/Event/TtlBattleCommon.h"

extern template std::vector<int>& std::vector<int>::operator=(const std::vector<int>&);  // 0x1400edd90

namespace XG {
namespace Game {
namespace Event {

namespace {

const int MOB_COUNT = 6;     // of a team
const int BOARD_FIRST = 6;   // places of the first team on the board
const int BOARD_SECOND = 18;  // and of the second team

const float MAX_RATE = 99999.0f;

inline float Abs(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

inline float ClampRate(float rate) {
    if (rate < 0.0f) return 0.0f;
    return rate < MAX_RATE ? rate : MAX_RATE;
}

inline int GetTeamOfMob(int mob) {
    if (mob >= 0 && mob <= 5) return 0;
    if (mob >= 6 && mob <= 11) return 1;
    return -1;
}

}  // namespace

TtlFigure::TtlFigure() { Clear(); }

void TtlFigure::Clear() {
    m_mob = -1;
    m_state = STATE_NONE;
    m_place = -1;
    m_record = TtlFigureRecord();
    m_unk024 = 0;
    m_stats = TtlFigureStats();
    m_base_stats = TtlFigureStats();
    m_unk050 = m_stats.m_value;
    m_skill_lists[0] = TtlSkillList(1);
    for (int i = 1; i < 4; ++i) m_skill_lists[i] = TtlSkillList();
    m_active_skills.clear();
}

void TtlFigure::ClearActiveSkills() {
    m_active_skills.clear();
    UpdateStats();
}

void TtlFigure::RemoveSkillsOfOtherTeam() {
    if (IsFirstTeam()) {
        for (auto active = m_active_skills.begin(); active != m_active_skills.end();) {
            if (active->m_unk00 >= MOB_COUNT) {
                active = m_active_skills.erase(active);
            } else {
                ++active;
            }
        }
    } else {
        for (auto active = m_active_skills.begin(); active != m_active_skills.end();) {
            if (active->m_unk00 < MOB_COUNT) {
                active = m_active_skills.erase(active);
            } else {
                ++active;
            }
        }
    }
    UpdateStats();
}

void TtlFigure::CopyTo(TtlFigure* other) {
    other->m_mob = m_mob;
    other->m_state = m_state;
    other->m_place = m_place;
    other->m_record = m_record;
    other->m_unk024 = m_unk024;
    other->m_stats = m_stats;
    other->m_base_stats = m_base_stats;
    other->m_unk050 = m_unk050;
    for (int i = 0; i < 4; ++i) other->m_skill_lists[i] = m_skill_lists[i];
    other->m_active_skills = m_active_skills;
}

void TtlFigure::CopySkillsTo(TtlFigure* other) {
    for (const TtlActiveSkill& active : m_active_skills) {
        other->Func908700(active.m_unk00, active.m_skill);
        if (other->m_active_skills.empty()) continue;
        TtlActiveSkill& copy = other->m_active_skills.back();
        if (active.m_figures.empty()) continue;
        switch (TtlSkillTable::Get()->Find(active.m_skill)->m_effect) {
            case 28:
            case 30:
            case 33:
            case 36:
            case 37:
            case 38:
                copy.m_figures = active.m_figures;
                break;
        }
    }
}

void TtlFigure::CountUnkD8() { ++m_counts.m_unk00; }

void TtlFigure::CountUnkD9() { ++m_counts.m_unk01; }

int TtlFigure::TakeValue(int amount) {
    if (amount > m_stats.m_value) amount = m_stats.m_value;
    m_stats.m_value -= amount;
    m_unk050 = m_stats.m_value;
    if (m_state == STATE_STANDING) {
        if (m_stats.m_value == 0) m_state = STATE_DOWN;
    } else if (m_state == STATE_DOWN) {
        if (m_stats.m_value > 0) m_state = STATE_STANDING;
    }
    return amount;
}

int TtlFigure::GetTeamNumber() { return GetTeam() + 1; }

float TtlFigure::GetRate64() {
    float rate = 1.0f;
    for (const TtlActiveSkill& active : m_active_skills) {
        rate = ClampRate(rate + TtlSkillTable::Get()->Find(active.m_skill)->m_rate64);
    }
    return rate;
}

int TtlFigure::GetChange2C() { return m_stats.m_unk04 - m_base_stats.m_unk04; }

float TtlFigure::GetRate68() {
    float rate = 1.0f;
    for (const TtlActiveSkill& active : m_active_skills) {
        rate = ClampRate(rate + TtlSkillTable::Get()->Find(active.m_skill)->m_rate68);
    }
    return rate;
}

int TtlFigure::GetChange30() { return m_stats.m_unk08 - m_base_stats.m_unk08; }

std::vector<int>* TtlFigure::GetSkillFigures(int skill) {
    for (TtlActiveSkill& active : m_active_skills) {
        if (TtlSkillTable::Get()->Find(active.m_skill)->m_effect == skill) return &active.m_figures;
    }
    return nullptr;
}

int TtlFigure::GetChange34() { return m_stats.m_unk0c - m_base_stats.m_unk0c; }

float TtlFigure::GetChange(int kind) {
    double change = 0.0;
    switch (kind) {
        case 0:
            change = static_cast<float>(GetChange2C());
            break;
        case 1:
            change = GetRate6C() - 1.0;
            break;
        case 2:
            change = GetRate64() - 1.0;
            break;
        case 3:
            change = static_cast<float>(GetChange30());
            break;
        case 5:
            change = GetRate68() - 1.0;
            break;
        case 7:
            change = static_cast<float>(GetChange34());
            break;
        case 8:
            for (const TtlActiveSkill& active : m_active_skills) {
                change += TtlSkillTable::Get()->Find(active.m_skill)->m_effect != 0 ? 1.0 : 0.0;
            }
            break;
    }
    float size = Abs(change);
    return size <= 0.009f ? 0.0 : change;
}

float TtlFigure::GetRate6C() {
    float rate = 1.0f;
    for (const TtlActiveSkill& active : m_active_skills) {
        rate += TtlSkillTable::Get()->Find(active.m_skill)->m_rate6c;
    }
    if (rate > 0.0f) return rate;
    return 0.0f;
}

int TtlFigure::Func9099F0(int skill) {
    for (const TtlActiveSkill& active : m_active_skills) {
        if (TtlSkillTable::Get()->Find(active.m_skill)->m_effect == skill) return active.m_unk10;
    }
    return -1;
}

void TtlFigure::SetUp(const TtlFigureSetup* setup) {
    if (!setup) return;
    Clear();
    m_mob = setup->m_mob;
    m_record = setup->m_record;
    m_unk024 = setup->m_unkc0;
    m_base_stats = setup->m_stats;
    for (int i = 0; i < 4; ++i) m_skill_lists[i] = setup->m_skill_lists[i];
    m_place = setup->m_place;
    m_stats.m_value = m_base_stats.m_value;
    m_unk050 = m_base_stats.m_value;
    m_state = STATE_STANDING;
    if (m_stats.m_value == 0) m_state = STATE_DOWN;
    m_stats.m_unk04 = (std::max)(m_base_stats.m_unk04, 0);
    m_stats.m_unk08 = (std::max)(m_base_stats.m_unk08, 0);
    m_stats.m_unk0c = (std::max)(m_base_stats.m_unk0c, 0);
    for (int i = 0; i < 4; ++i) {
        if (!HasSkillList(i)) continue;
        TtlSkillList* list = GetSkillListForUse(i);
        const TtlSkillRange* range = TtlSkillTable::Get()->FindRange(list->m_unk00 == 0, list->m_unk04);
        list->m_ids.clear();
        for (const TtlSkillRecord& record : range->m_records) {
            TtlSkillId entry;
            static_cast<TtlSkillKey&>(entry) = record.m_skill;
            entry.m_unk08 = record.m_uses;
            entry.m_unk0c = m_mob;
            entry.m_unk10 = 0;
            list->m_ids.push_back(entry);
        }
    }
    m_counts.m_unk00 = 0;
    m_counts.m_unk01 = 0;
    m_counts.m_unk04 = 0;
    m_counts.m_unk08 = 0;
    m_counts.m_unk0c = 0;
    m_setup = *setup;
}

void TtlFigure::RemoveSkill(int skill) {
    auto end = std::remove_if(m_active_skills.begin(), m_active_skills.end(), [skill](const TtlActiveSkill& active) {
        return TtlSkillTable::Get()->Find(active.m_skill)->m_effect == skill;
    });
    m_active_skills.erase(end, m_active_skills.end());
    UpdateStats();
}

void TtlFigure::UpdateTurns() {
    for (TtlActiveSkill& active : m_active_skills) {
        if (active.m_turns != -1) --active.m_turns;
    }
    auto end = std::remove_if(m_active_skills.begin(), m_active_skills.end(),
                              [](const TtlActiveSkill& active) { return active.m_turns == 0; });
    m_active_skills.erase(end, m_active_skills.end());
    UpdateStats();
}

int TtlFigure::Func909350(int amount) {
    if (amount > m_unk050) amount = m_unk050;
    m_counts.m_unk0c = amount;
    m_unk050 -= amount;
    return amount;
}

void TtlFigure::Func909370(int index, unsigned int skill) {
    TtlSkillList* list = GetSkillListForUse(index);
    if (skill < list->m_ids.size()) {
        TtlSkillId& id = list->m_ids[skill];
        if (id.m_unk08 >= 1) --id.m_unk08;
    }
}

int TtlFigure::GetUnk22() { return m_record.m_unk16; }

int TtlFigure::GetUnk20() { return m_record.m_unk14; }

int TtlFigure::IsFirstTeam() { return m_mob >= 0 && m_mob < MOB_COUNT; }

int TtlFigure::GetVfx() {
    if (m_state != STATE_NONE && m_mob != -1) return m_mob;
    return -1;
}

int TtlFigure::GetPosition() {
    if (m_place < BOARD_FIRST) return -1;
    if (m_place > BOARD_FIRST + 5) {
        if (m_place >= BOARD_SECOND && m_place <= BOARD_SECOND + 5) return m_place - BOARD_SECOND;
        return -1;
    }
    return m_place - BOARD_FIRST;
}

TtlSkillList* TtlFigure::GetSkillList(int index) {
    if (index >= 0 && index < 4) return &m_skill_lists[index];
    static TtlSkillList s_none;  // 0x1414c4b18
    return &s_none;
}

// The table's entries are const, the declaration in the callers is not.
TtlSkillRange* TtlFigure::GetSkillRange(int index) {
    TtlSkillList* list = GetSkillList(index);
    int id = list->m_ids.empty() ? -1 : list->m_ids.front().m_id;
    return const_cast<TtlSkillRange*>(TtlSkillTable::Get()->Func907370(id));
}

const TtlSkillRecord* TtlFigure::GetSkillRecord(int index, int unk1) {
    TtlSkillList* list = GetSkillList(index);
    int id = list->m_ids.empty() ? -1 : list->m_ids.front().m_id;
    return TtlSkillTable::Get()->GetRecord(id, unk1);
}

int TtlFigure::GetUnkD8() { return m_counts.m_unk00; }

int TtlFigure::GetUnkD9() { return m_counts.m_unk01; }

TtlSkillList* TtlFigure::GetSkillListForUse(int index) {
    if (index >= 0 && index < 4) return &m_skill_lists[index];
    static TtlSkillList s_none;  // 0x1414c4b38
    return &s_none;
}

int TtlFigure::GetUnk4D() { return m_base_stats.m_unk11; }

int TtlFigure::GetUnk4E() { return m_base_stats.m_unk12; }

int TtlFigure::GetUnk4C() { return m_base_stats.m_unk10; }

int TtlFigure::GetUnk4F() { return m_base_stats.m_unk13; }

int TtlFigure::GetTeam() { return m_mob >= 0 && m_mob < MOB_COUNT ? 0 : 1; }

float TtlFigure::Func909D00() {
    if (m_base_stats.m_value <= 0 || m_stats.m_value < 0) return 0.0f;
    int value = m_stats.m_value < m_unk050 ? m_stats.m_value : m_unk050;
    return value * 100.0f / m_base_stats.m_value;
}

int TtlFigure::AddValue(int amount) {
    if (m_stats.m_value + amount > m_base_stats.m_value) amount = m_base_stats.m_value - m_stats.m_value;
    m_stats.m_value += amount;
    m_unk050 = m_stats.m_value;
    if (m_state == STATE_STANDING) {
        if (m_stats.m_value == 0) m_state = STATE_DOWN;
    } else if (m_state == STATE_DOWN) {
        if (m_stats.m_value > 0) m_state = STATE_STANDING;
    }
    return amount;
}

void TtlFigure::Func90A1B0() {
    if (m_setup.m_mob != -1) SetUp(&m_setup);
}

int IsPosition(int position) { return position >= 0 && position <= 5; }

int IsMobOfSecondTeam(int mob) { return mob >= 6 && mob <= 11; }

int TtlFigure::Func90A1F0() { return m_stats.m_value > 0; }

int TtlFigure::Func90A200() { return m_stats.m_value > 0 && m_unk050 > 0; }

int TtlFigure::HasSkill(int skill) {
    for (const TtlActiveSkill& active : m_active_skills) {
        if (TtlSkillTable::Get()->Find(active.m_skill)->m_effect == skill) return 1;
    }
    return 0;
}

int TtlFigure::HasSkillOf(int skill, int unk00) {
    for (const TtlActiveSkill& active : m_active_skills) {
        if (active.m_unk00 == unk00 && TtlSkillTable::Get()->Find(active.m_skill)->m_effect == skill) return 1;
    }
    return 0;
}

int TtlFigure::Func90A360() { return m_state != STATE_NONE && m_mob != -1; }

int TtlFigure::Func90A380() {
    if (GetPosition() == -1) return 0;
    return 1;
}

int TtlFigure::HasSkillList(int index) {
    if (GetSkillList(index)->m_unk04 < 0) return 0;
    return 1;
}

int TtlFigure::Func90A3D0() { return IsLeaderMob(m_mob); }

int IsLeaderMob(int mob) { return mob == 0 || mob == 6; }

int TtlFigure::Func90A410() {
    if (m_mob >= 1 && m_mob <= 5) return 1;
    return m_mob >= 7 && m_mob <= 11;
}

int IsMemberMob(int mob) {
    return (mob >= 1 && mob <= 5) || (mob >= 7 && mob <= 11);
}

int GetOtherTeam(int team) { return team == 0; }

int TtlFigure::CanUseSkill(int index) {
    for (const TtlSkillId& id : GetSkillList(index)->m_ids) {
        if (id.m_unk08 == -1 || id.m_unk08 > 0) return 1;
    }
    return 0;
}

int IsSameTeam(int mob1, int mob2) {
    if (mob1 == -1 || mob2 == -1) return 0;
    if (GetTeamOfMob(mob1) == GetTeamOfMob(mob2)) return 1;
    return 0;
}

int IsFigure(int mob) { return mob != -1 && !(mob >= 12 && mob <= 14); }

void TtlFigure::SetSkillUsed(int index, unsigned int skill) {
    TtlSkillList* list = GetSkillListForUse(index);
    if (skill < list->m_ids.size()) list->m_ids[skill].m_unk10 = 1;
}

void TtlFigure::SetPosition(int position) {
    if (position == -1) return;
    if (IsFirstTeam()) {
        m_place = position + BOARD_FIRST;
    } else {
        m_place = position + BOARD_SECOND;
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
