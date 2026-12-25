#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

namespace {

const int MOB_COUNT = 6;     // of a team
const int BOARD_FIRST = 6;   // places of the first team on the board
const int BOARD_SECOND = 18;  // and of the second team

inline int GetTeamOfMob(int mob) {
    if (mob >= 0 && mob <= 5) return 0;
    if (mob >= 6 && mob <= 11) return 1;
    return -1;
}

}  // namespace

int TtlFigure::Func909350(int amount) {
    if (amount > m_unk050) amount = m_unk050;
    m_unk0e4 = amount;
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

int TtlFigure::GetUnk22() { return m_unk022; }

int TtlFigure::GetUnk20() { return m_unk020; }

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

int TtlFigure::GetUnkD8() { return m_unk0d8; }

int TtlFigure::GetUnkD9() { return m_unk0d9; }

TtlSkillList* TtlFigure::GetSkillListForUse(int index) {
    if (index >= 0 && index < 4) return &m_skill_lists[index];
    static TtlSkillList s_none;  // 0x1414c4b38
    return &s_none;
}

int TtlFigure::GetUnk4D() { return m_unk04d; }

int TtlFigure::GetUnk4E() { return m_unk04e; }

int TtlFigure::GetUnk4C() { return m_unk04c; }

int TtlFigure::GetUnk4F() { return m_unk04f; }

int TtlFigure::GetTeam() { return m_mob >= 0 && m_mob < MOB_COUNT ? 0 : 1; }

float TtlFigure::Func909D00() {
    if (m_max_value <= 0 || m_value < 0) return 0.0f;
    int value = m_value < m_unk050 ? m_value : m_unk050;
    return value * 100.0f / m_max_value;
}

int TtlFigure::AddValue(int amount) {
    if (m_value + amount > m_max_value) amount = m_max_value - m_value;
    m_value += amount;
    m_unk050 = m_value;
    if (m_state == STATE_STANDING) {
        if (m_value == 0) m_state = STATE_DOWN;
    } else if (m_state == STATE_DOWN) {
        if (m_value > 0) m_state = STATE_STANDING;
    }
    return amount;
}

void TtlFigure::Func90A1B0() {
    if (m_unk110 != -1) SetRecord(*reinterpret_cast<const TtlFigureRecord*>(&m_unk110));
}

int IsPosition(int position) { return position >= 0 && position <= 5; }

int IsMobOfSecondTeam(int mob) { return mob >= 6 && mob <= 11; }

int TtlFigure::Func90A1F0() { return m_value > 0; }

int TtlFigure::Func90A200() { return m_value > 0 && m_unk050 > 0; }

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
