#pragma once

#include "Game/Battle/CharacterFileTable.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The slots of the quest's file table (quest system +0x900).
// The scripts of the quest take the slots from 0 on.
enum QuestFileSlot {
    kQuestFileCast = 0x9,           // .qml, the cast list
    kQuestFileTalk = 0xa,           // .qbt, the conversations
    kQuestFileDemoList = 0xb,       // the list of the movies
    kQuestFileMessage = 0xc,        // the texts of the conversations
    kQuestFileMessageVoice = 0xd,   // their voices
    kQuestFileCutsceneMessage = 0xe,
    kQuestFileHudMessage = 0x12,
    kQuestFileTitles = 0x13,        // titles and descriptions of all quests of a type
};

// GUESS: names of the functions below.
void RequestQuestScript(Battle::CharacterFileTable* files, const char* folder, const char* name,
                        int type, int id, int slot);                            // 0x1407fea00
void RequestQuestCast(Battle::CharacterFileTable* files, const char* folder, int type);  // 0x1407fedf0
void RequestQuestTalk(Battle::CharacterFileTable* files, const char* folder, int type);  // 0x1407ff280
void RequestDemoMovieList(Battle::CharacterFileTable* files);                   // 0x1407fe990
void RequestQuestHudMessage(Battle::CharacterFileTable* files);                 // 0x1407ff8e0
void RequestCutsceneMessage(Battle::CharacterFileTable* files, const char* name);  // 0x1407ff950
void RequestQuestMessage(Battle::CharacterFileTable* files, const char* name);  // 0x1407ffaa0
void RequestQuestTitles(Battle::CharacterFileTable* files, int type);           // 0x1407ffcd0

// The file of a slot, or null while it is not loaded.
const void* GetQuestFile(Battle::CharacterFileTable* files, int slot);  // 0x140800870

}  // namespace Quest
}  // namespace Game
}  // namespace XG
