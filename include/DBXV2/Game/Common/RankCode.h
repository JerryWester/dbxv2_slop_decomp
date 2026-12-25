#pragma once

namespace XG {
namespace Game {

// The rating points of a match between two players. There are three tables: of
// the ranked battles, of the figure battles and of a third mode. GUESS: every
// name in this file and what the third table is for.

// result is that of the first player: 0 won, 1 drawn, 2 lost. Gives what both
// players gain; below 0 it is a loss, which never exceeds the points there are.
void sub_1402a9750(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2);  // ranked
void sub_1402a9760(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2);  // figures
void sub_1402a9770(int result, unsigned int points1, unsigned int points2, int* gain1, int* gain2);  // third

// The rank, 0 to 19, that the points give.
int sub_1402a9780(int mode, unsigned int points);  // 1 and 2: third, 3: figures, else ranked
int sub_1402a97b0(unsigned int points);            // ranked
int sub_1402a97c0(unsigned int points);            // figures
int sub_1402a97d0(unsigned int points);            // third

}  // namespace Game
}  // namespace XG
