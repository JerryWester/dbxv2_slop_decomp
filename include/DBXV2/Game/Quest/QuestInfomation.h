#pragma once

namespace XG {
namespace Game {
namespace Quest {

// The messages of a quest beside its conversations (QuestInfomationWindow).
// GUESS: names.
int IsInfomationReady();  // 0x140817d90, 1 when the panel is closed and no message waits
// message: number of a talk of kind kSpecial. cast: who speaks, or -1. without_speaker: the
// panel shows no name.
void AddInfomation(int message, int cast, int without_speaker);  // 0x1408198e0
void CloseInfomation();   // 0x140819910

}  // namespace Quest
}  // namespace Game
}  // namespace XG
