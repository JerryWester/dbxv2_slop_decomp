#pragma once

#include <cstddef>
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

class CharacterFileHandle;

struct CharacterFileEntry {
    char path[0x40];
    unsigned char unknown40[8];
    CharacterFileHandle* handle;
    unsigned char unknown50[8];
};

class CharacterFileTable {
public:
    unsigned char unknown00[8];
    std::vector<CharacterFileEntry> entries;
};

CharacterFileHandle* GetCharacterFileHandle(const CharacterFileTable* table, unsigned int index);
const void* GetLoadedCharacterFile(const CharacterFileTable* table, unsigned int index);
const void* GetLoadedCharacterFileByPath(const CharacterFileTable* table, const char* path);
std::size_t GetCharacterFileCount(const CharacterFileTable* table);
const CharacterFileEntry* GetCharacterFileEntry(const CharacterFileTable* table, unsigned int index);
unsigned int GetLoadedCharacterFileSize(const CharacterFileTable* table, unsigned int index);
int FindCharacterFileIndex(const CharacterFileTable* table, const char* path);

}  // namespace Battle
}  // namespace Game
}  // namespace XG
