#pragma once

namespace XG {
namespace Game {

// The names of the nodes and body parts of a character and the list of all
// characters (the .cms). Other units declare some of these functions under
// other names. GUESS: all names except GetCharacterCode.

// Slots of the 35 named nodes, 0 is "b_C_Base". Below 0: unknown name.
int FindCharaNodeSlot(const char* name);      // 0x14028fea0
const char* GetCharaNodeSlotName(int slot);   // 0x14028ff20
// The ten body parts, "Face_base" to "Boots".
const char* GetCharaPartName(int part);       // 0x14028ff40

// Characters have a number, three letters and a place in the list.
const char* GetCharacterCode(int chara);      // 0x14028ff60
int CharIndexToId(int index);                 // 0x14028ffa0, -1: none
int CharCodeToId(const char* code);           // 0x140290000, -1: none

// The created characters have the numbers 100 to 109.
int IsAvatar(int chara);        // 0x1402900c0
int IsFemaleAvatar(int chara);  // 0x1402900d0
int IsMaleAvatar(int chara);    // 0x1402900f0

}  // namespace Game
}  // namespace XG
