#include "Game/Common/RankCode.h"

namespace XG {
namespace Game {
namespace {

enum { RANK_COUNT = 20, RESULT_COUNT = 3 };
enum Result { RESULT_WON = 0, RESULT_DRAWN = 1, RESULT_LOST = 2 };

}  // namespace

// The points from which on a rank begins, and the points for a result by the
// own rank and that of the other player.
extern const unsigned int dat_140f9f900[RANK_COUNT + 1];
extern const int dat_140f9f960[RESULT_COUNT][RANK_COUNT][RANK_COUNT];
extern const unsigned int dat_140fa0c20[RANK_COUNT + 1];
extern const int dat_140fa0c80[RESULT_COUNT][RANK_COUNT][RANK_COUNT];
extern const unsigned int dat_140fa1f40[RANK_COUNT + 1];
extern const int dat_140fa1fa0[RESULT_COUNT][RANK_COUNT][RANK_COUNT];

inline int FindRank(const unsigned int (&limits)[RANK_COUNT + 1], unsigned int points) {
    for (unsigned int i = 0; i < RANK_COUNT; ++i) {
        if (points < limits[i + 1]) {
            return i;
        }
    }
    return RANK_COUNT - 1;
}

template <const unsigned int (&LIMITS)[RANK_COUNT + 1], const int (&GAINS)[RESULT_COUNT][RANK_COUNT][RANK_COUNT]>
struct RankTable {
    static void GetGains(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2);
    static int GetRank(unsigned int points);
};

template <const unsigned int (&LIMITS)[RANK_COUNT + 1], const int (&GAINS)[RESULT_COUNT][RANK_COUNT][RANK_COUNT]>
void RankTable<LIMITS, GAINS>::GetGains(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2) {
    const int rank1 = FindRank(LIMITS, points1);
    const int rank2 = FindRank(LIMITS, points2);
    const int other = result == RESULT_WON ? RESULT_LOST : result == RESULT_DRAWN ? RESULT_DRAWN : RESULT_WON;
    *gain1 = GAINS[result][rank1][rank2];
    if (result == RESULT_LOST) {
        *gain1 = -*gain1;
    }
    *gain2 = GAINS[other][rank2][rank1];
    if (other == RESULT_LOST) {
        *gain2 = -*gain2;
    }
    if (static_cast<int>(points1 + *gain1) < 0) {
        *gain1 = -static_cast<int>(points1);
    }
    if (static_cast<int>(points2 + *gain2) < 0) {
        *gain2 = -static_cast<int>(points2);
    }
}

template <const unsigned int (&LIMITS)[RANK_COUNT + 1], const int (&GAINS)[RESULT_COUNT][RANK_COUNT][RANK_COUNT]>
int RankTable<LIMITS, GAINS>::GetRank(unsigned int points) {
    return FindRank(LIMITS, points);
}

typedef RankTable<dat_140f9f900, dat_140f9f960> RankedTable;
typedef RankTable<dat_140fa0c20, dat_140fa0c80> FigureTable;
typedef RankTable<dat_140fa1f40, dat_140fa1fa0> ThirdTable;

void sub_1402a9750(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2) {
    RankedTable::GetGains(result, points1, points2, gain1, gain2);
}

void sub_1402a9760(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2) {
    FigureTable::GetGains(result, points1, points2, gain1, gain2);
}

void sub_1402a9770(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2) {
    ThirdTable::GetGains(result, points1, points2, gain1, gain2);
}

int sub_1402a9780(int mode, unsigned int points) {
    switch (mode) {
    case 1:
    case 2:
        return ThirdTable::GetRank(points);
    case 3:
        return FigureTable::GetRank(points);
    default:
        return RankedTable::GetRank(points);
    }
}

int sub_1402a97b0(unsigned int points) {
    return RankedTable::GetRank(points);
}

int sub_1402a97c0(unsigned int points) {
    return FigureTable::GetRank(points);
}

int sub_1402a97d0(unsigned int points) {
    return ThirdTable::GetRank(points);
}

}  // namespace Game
}  // namespace XG
