#pragma once

namespace XG {
namespace Game {
namespace Quest {

// Free helpers of the quest code. GUESS: all names. Units that were written
// earlier declare them by their address.

// The random number seed, taken into the range up to count. A seed that is
// equal to count gives 0; a smaller one is returned as it is.
int WrapSeed(int seed, int count);  // 0x1408141c0
// A pick of 17 or 45 follows the area: 17 in area 1, 45 in area 2.
int GetAreaPick(int pick, int area);  // 0x1408141f0
// Which of the effects of a transformed fighter a character uses, -1: none.
int GetCharaEffectKind(int chara);  // 0x1408145c0
// The folder of the files of a quest type. The first one leads to the main
// folder for the types that share it (HLQ).
const char* GetTypeFilePath(int type);  // 0x140814850
const char* GetTypeFolder(int type);    // 0x140814970

// A form of a fighter has three numbers: the one in the quest files, the
// one of the talk files and the one of the character table.
int FormToFace(int form);          // 0x140814da0, unknown ones unchanged
int FaceToTalkFace(int face);      // 0x140814ee0, 0: unknown
int FaceToForm(int face);          // 0x1408150d0, unknown ones unchanged
int TalkFaceToFace(int talkFace);  // 0x140815300, -1: unknown
// The line of a remark for a situation, -1: none.
int GetRemarkLine(int situation);  // 0x140814fd0

}  // namespace Quest
}  // namespace Game
}  // namespace XG
