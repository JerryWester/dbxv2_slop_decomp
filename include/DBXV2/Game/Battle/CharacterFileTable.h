#pragma once

#include <cstddef>
#include <cstring>
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

class CharacterFileHandle;

struct CharacterFileEntry {
    CharacterFileEntry() : loadFlags(0), handle(nullptr), requestFlags(0x80) {
        std::memset(path, 0, sizeof(path));
    }

    char path[0x40];
    unsigned int loadFlags;
    CharacterFileHandle* handle;
    unsigned int requestFlags;
};

class CharacterFileTable {
public:
    CharacterFileTable() = default;
    explicit CharacterFileTable(int count);
    ~CharacterFileTable();
    CharacterFileTable(const CharacterFileTable&) = delete;
    CharacterFileTable& operator=(const CharacterFileTable&) = delete;

    // GUESS: name. Constructor stores the sign-extended requested count.
    // Its relationship to entries after construction is not recovered.
    long long initialCount;
    std::vector<CharacterFileEntry> entries;
};

CharacterFileHandle* GetCharacterFileHandle(const CharacterFileTable* table, unsigned int index);
const void* GetLoadedCharacterFile(const CharacterFileTable* table, unsigned int index);
const void* GetLoadedCharacterFileByPath(const CharacterFileTable* table, const char* path);
unsigned int GetCharacterFileCount(const CharacterFileTable* table);
const CharacterFileEntry* GetCharacterFileEntry(const CharacterFileTable* table, unsigned int index);
unsigned int GetLoadedCharacterFileSize(const CharacterFileTable* table, unsigned int index);
int FindCharacterFileIndex(const CharacterFileTable* table, const char* path);

void ClearCharacterFiles(CharacterFileTable* table);
int AreCharacterFilesReady(const CharacterFileTable* table);
int AreCharacterFilesLoading(const CharacterFileTable* table);
void RequestCharacterFiles(CharacterFileTable* table);
void OpenCharacterFilesImmediate(CharacterFileTable* table);
unsigned int SetCharacterFile(CharacterFileTable* table, unsigned int index, const char* path,
                              unsigned int loadFlags, unsigned int requestFlags);
int AppendCharacterFile(CharacterFileTable* table, const char* path,
                        unsigned int loadFlags, unsigned int requestFlags);
void ReleaseCharacterFiles(CharacterFileTable* table);
void ResetCharacterFile(CharacterFileTable* table, int index);

}  // namespace Battle
}  // namespace Game
}  // namespace XG
