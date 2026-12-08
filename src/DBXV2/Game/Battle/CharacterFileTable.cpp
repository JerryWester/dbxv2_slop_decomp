#include "Game/Battle/CharacterFileTable.h"

#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

static_assert(sizeof(CharacterFileEntry) == 0x58, "Character file entry stride");
static_assert(offsetof(CharacterFileEntry, handle) == 0x48, "Character file handle offset");

namespace {

template <typename Result, std::size_t slot>
__forceinline Result getLoadedFileProperty(const CharacterFileTable* table, unsigned int index) {
    if (table->entries.size() > index) {
        auto* handle = table->entries[index].handle;
        if (handle) {
            using Method = Result (*)(const CharacterFileHandle*);
            const auto* methods = *reinterpret_cast<const Method* const*>(handle);
            return methods[slot](handle);
        }
    }
    return Result{};
}

}  // namespace

CharacterFileHandle* GetCharacterFileHandle(const CharacterFileTable* table, unsigned int index) {
    if (table->entries.size() <= index)
        return nullptr;
    return table->entries[index].handle;
}

const void* GetLoadedCharacterFile(const CharacterFileTable* table, unsigned int index) {
    return getLoadedFileProperty<const void*, 4>(table, index);
}

const void* GetLoadedCharacterFileByPath(const CharacterFileTable* table, const char* path) {
    const int index = FindCharacterFileIndex(table, path);
    if (index <= 0)
        return nullptr;
    return getLoadedFileProperty<const void*, 4>(table, index);
}

std::size_t GetCharacterFileCount(const CharacterFileTable* table) {
    return table->entries.size();
}

const CharacterFileEntry* GetCharacterFileEntry(const CharacterFileTable* table, unsigned int index) {
    if (table->entries.size() <= index)
        return nullptr;
    return &table->entries[index];
}

unsigned int GetLoadedCharacterFileSize(const CharacterFileTable* table, unsigned int index) {
    return getLoadedFileProperty<unsigned int, 7>(table, index);
}

int FindCharacterFileIndex(const CharacterFileTable* table, const char* path) {
    if (!path)
        return 0;

    const auto length = static_cast<unsigned int>(std::strlen(path));
    for (std::size_t i = 0; i < table->entries.size(); ++i) {
        const char* candidate = table->entries[i].path;
        if (length == std::strlen(candidate) && std::strncmp(path, candidate, length) == 0)
            return static_cast<int>(i);
    }
    return -1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
