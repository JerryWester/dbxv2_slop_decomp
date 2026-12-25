#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

namespace {
const float MAX_SIZE = 0.99f;
const int MAX_GAUGE = 100;
}  // namespace

TtlTeam::TtlTeam() {
    Init(-1);
}

float TtlTeam::Func90CE20(float size) {
    float last = m_size;
    if (m_ball_used || m_start_size >= MAX_SIZE) return 0.0f;
    m_start_size = last;
    m_size = last + size < MAX_SIZE ? last + size : MAX_SIZE;
    return m_size - last;
}

int TtlTeam::Func90CE60(int percent, int hold) {
    if (m_gauge + percent > MAX_GAUGE) {
        percent = MAX_GAUGE - m_gauge;
    } else if (m_gauge + percent < 0) {
        percent = -m_gauge;
    }
    if (percent > 0) {
        TtlFigure* figure = g_141581440->GetFigure(m_team ? 6 : 0);
        if (figure->HasSkill(44)) return 0;
    }
    m_gauge += percent;
    if (hold && m_gauge == MAX_GAUGE) {
        m_gauge = MAX_GAUGE - 1;
        if (percent > 0) percent--;
    }
    return percent;
}

void TtlTeam::CopyTo(TtlTeam* other) {
    other->m_team = m_team;
    other->m_first = m_first;
    other->m_target_count = m_target_count;
    other->m_figures = m_figures;
    other->m_targets = m_targets;
    other->m_mobs = m_mobs;
    other->m_shown_gauge = m_shown_gauge;
    other->m_gauge = m_gauge;
    other->m_ball_used = m_ball_used;
    other->m_size = m_size;
    other->m_start_size = m_start_size;
}

int TtlTeam::GetTargetCount() {
    return m_targets.size();
}

int TtlTeam::GetFormation() {
    return m_mobs.size();
}

void TtlTeam::Init(int team) {
    m_team = team;
    m_first = team == 0;
    m_unk08 = team == 0;
    m_place = team == 0 ? 10 : 22;
    m_target_count = 0;
    m_figures.clear();
    m_targets.clear();
    m_mobs.clear();
    m_shown_gauge = 0;
    m_gauge = 0;
    m_ball_used = 0;
    m_size = 0.0f;
    m_start_size = 0.0f;
}

int TtlTeam::Func90CFE0() {
    return m_size == MAX_SIZE;
}

int TtlTeam::Func90D000() {
    return m_shown_gauge == MAX_GAUGE;
}

int sub_14090d010(int team) {
    return team == 0 || team == 1;
}

void TtlTeam::Func90D020() {
    if (m_ball_used) return;
    m_size = 0.0f;
    m_start_size = 0.0f;
    m_ball_used = 1;
}

void TtlTeam::SetFirst(int first, int unk08) {
    m_first = first;
    m_unk08 = unk08;
}

void TtlTeam::SetSize(float size) {
    m_start_size = m_size;
    m_size = size;
}

void TtlTeam::ShowGauge() {
    m_shown_gauge = m_gauge;
}

void TtlTeam::UpdateTargets(TtlFigure (&figures)[14]) {
    m_targets.clear();
    for (TtlFigure& figure : figures) {
        if (figure.Func90A360() && figure.Func90A1F0() && figure.Func90A410() && figure.GetTeam() == m_team) {
            m_targets.push_back(figure.GetMob());
        }
    }
}

void TtlTeam::KeepTargetCount() {
    m_target_count = GetTargetCount();
}

void TtlTeam::UpdateFigures(TtlFigure (&figures)[14]) {
    m_figures.clear();
    for (TtlFigure& figure : figures) {
        if (figure.Func90A360() && figure.Func90A410() && figure.GetTeam() == m_team) {
            m_figures.push_back(figure.GetMob());
        }
    }
    UpdateTargets(figures);
}

void TtlTeam::UpdateMobs(TtlBoard* board) {
    std::vector<int>& mobs = m_mobs;
    mobs.clear();
    for (int i = 0; i < 6; ++i) {
        int mob = board->GetFigure(m_team, i);
        if (mob != -1) mobs.push_back(mob);
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
