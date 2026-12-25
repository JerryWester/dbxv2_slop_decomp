#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

void TtlBoard::CopyTo(TtlBoard* board) const { *board = *this; }

int GetPositionBehind(int position) {
    if (position != -1 && position + 3 < 6) return position + 3;
    return -1;
}

int GetPositionBefore(int position) {
    if (position != -1 && position - 3 >= 0) return position - 3;
    return -1;
}

int GetPositionAhead(int position) {
    if (position != -1 && position % 3 > 0) return position - 1;
    return -1;
}

int GetPositionAfter(int position) {
    if (position != -1 && position % 3 + 1 < 3) return position + 1;
    return -1;
}

int TtlBoard::GetFigureBehind(int team, int position) { return GetFigure(team, GetPositionBehind(position)); }

int TtlBoard::GetFigure(int team, int position) {
    if (position == -1 || position == 6) return -1;
    return m_figures[team][position];
}

int TtlBoard::CountPlaced(int team) {
    int count = 0;
    for (int figure : m_figures[team]) {
        if (figure != -1) ++count;
    }
    return count;
}

int GetPlaceAt(int team, int position) {
    int place = -1;
    if (position == -1) return place;
    if (team == 0) {
        place = position + 6;
    } else if (team == 1) {
        place = position + 18;
    }
    return place;
}

int TtlBoard::GetFigureBefore(int team, int position) {
    if (position != -1 && position - 3 >= 0) return GetFigure(team, position - 3);
    return -1;
}

int TtlBoard::FindPosition(int team, int figure) {
    for (unsigned int i = 0; i < 6; ++i) {
        if (m_figures[team][i] == figure) return i;
    }
    return -1;
}

void TtlBoard::GetRow(int team, int position, int* figures) {
    if (Func90BBC0(position)) {
        figures[0] = m_figures[team][0];
        figures[1] = m_figures[team][1];
        figures[2] = m_figures[team][2];
    } else if (Func90B900(position)) {
        figures[0] = m_figures[team][3];
        figures[1] = m_figures[team][4];
        figures[2] = m_figures[team][5];
    }
}

int TtlBoard::GetFigureAfter(int team, int position) { return GetFigure(team, GetPositionAfter(position)); }

int TtlBoard::GetFigureAhead(int team, int position) { return GetFigure(team, GetPositionAhead(position)); }

int GetTeamOfPlace(int place) {
    if (place >= 0 && place <= 11) return 0;
    if (place >= 12 && place <= 23) return 1;
    return -1;
}

void TtlBoard::GetColumn(int team, int position, int* figures) {
    if (Func90BBE0(position)) {
        figures[0] = m_figures[team][0];
        figures[1] = m_figures[team][3];
    } else if (Func90B920(position)) {
        figures[0] = m_figures[team][1];
        figures[1] = m_figures[team][4];
    } else if (IsLastColumn(position)) {
        figures[0] = m_figures[team][2];
        figures[1] = m_figures[team][5];
    }
}

void TtlBoard::Clear() {
    for (auto& team : m_figures) {
        for (int& figure : team) figure = -1;
    }
}

int Func90B8F0(int place) { return place >= 0 && place <= 11; }

int Func90B900(int position) {
    if (position == -1) return 0;
    return position / 3 == 1;
}

int Func90B920(int position) {
    if (position == -1) return 0;
    return position % 3 == 1;
}

int TtlBoard::HasFigureBehind(int team, int position) {
    if (GetFigureBehind(team, position) != -1) return 1;
    return 0;
}

int TtlBoard::Func90B990(int team, int position) {
    if (position == -1 || position == 6) return 0;
    return m_figures[team][position] != -1;
}

int TtlBoard::HasFigureBefore(int team, int position) {
    if (GetFigureBefore(team, position) != -1) return 1;
    return 0;
}

int TtlBoard::IsRowComplete(int team, int position) {
    if (Func90BBC0(position)) {
        if (m_figures[team][0] != -1 && m_figures[team][1] != -1 && m_figures[team][2] != -1) return 1;
    } else if (Func90B900(position)) {
        if (m_figures[team][3] != -1 && m_figures[team][4] != -1 && m_figures[team][5] != -1) return 1;
    }
    return 0;
}

int TtlBoard::HasFigureAfter(int team, int position) {
    if (GetFigureAfter(team, position) != -1) return 1;
    return 0;
}

int TtlBoard::HasFigureAhead(int team, int position) {
    if (GetFigureAhead(team, position) != -1) return 1;
    return 0;
}

int TtlBoard::IsColumnComplete(int team, int position) {
    if (Func90BBE0(position)) {
        if (m_figures[team][0] != -1 && m_figures[team][3] != -1) return 1;
    } else if (Func90B920(position)) {
        if (m_figures[team][1] != -1 && m_figures[team][4] != -1) return 1;
    } else if (IsLastColumn(position)) {
        if (m_figures[team][2] != -1 && m_figures[team][5] != -1) return 1;
    }
    return 0;
}

int IsBench(int place) { return (place >= 1 && place <= 5) || (place >= 13 && place <= 17); }

int Func90BBC0(int position) {
    if (position == -1) return 0;
    return position / 3 == 0;
}

int Func90BBE0(int position) {
    if (position == -1) return 0;
    return position % 3 == 0;
}

int IsLastColumn(int position) {
    if (position == -1) return 0;
    return position % 3 == 2;
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
