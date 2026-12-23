#include "XG/Heap.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/FileSystemAccess.h"

#include <cstring>

// The target delegates cleanup to a separate standard-library instantiation.
extern template std::vector<XG::Game::Battle::CharacterFileEntry>::~vector();

namespace XG {
namespace Game {
namespace Battle {

static_assert(offsetof(CharacterFileTable, initialCount) == 0, "Stored constructor count offset");
static_assert(sizeof(long long) == 8, "Stored constructor count width");
static_assert(offsetof(CharacterFileTable, entries) == 8, "Character file vector offset");
static_assert(sizeof(CharacterFileEntry) == 0x58, "Character file entry stride");
static_assert(offsetof(CharacterFileEntry, handle) == 0x48, "Character file handle offset");

namespace {

template <typename Result, std::size_t slot>
__forceinline Result callHandle(const CharacterFileHandle* handle) {
    using Method = Result (*)(const CharacterFileHandle*);
    const auto* methods = *reinterpret_cast<const Method* const*>(handle);
    return methods[slot](handle);
}

__forceinline void releaseFiles(CharacterFileTable* table) {
    for (std::size_t i = 0; i < table->entries.size(); ++i) {
        auto* handle = table->entries[i].handle;
        if (handle) {
            Common::ReleaseFile(handle);
            table->entries[i].handle = nullptr;
        }
    }
}

template <typename Result, std::size_t slot>
__forceinline Result getLoadedFileProperty(const CharacterFileTable* table, unsigned int index) {
    if (table->entries.size() > index) {
        auto* handle = table->entries[index].handle;
        if (handle)
            return callHandle<Result, slot>(handle);
    }
    return Result{};
}

}  // namespace

CharacterFileTable::CharacterFileTable(int count)
    : initialCount(count) {
    entries.reserve(count);
}

CharacterFileTable::~CharacterFileTable() {
    releaseFiles(this);
    entries.clear();
}

void ClearCharacterFiles(CharacterFileTable* table) {
    releaseFiles(table);
    table->entries.clear();
}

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

unsigned int GetCharacterFileCount(const CharacterFileTable* table) {
    return static_cast<unsigned int>(table->entries.size());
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

int AreCharacterFilesReady(const CharacterFileTable* table) {
    for (std::size_t i = 0; i < table->entries.size(); ++i) {
        const auto* handle = table->entries[i].handle;
        if (handle && !callHandle<int, 1>(handle))
            return 0;
    }
    return 1;
}

int AreCharacterFilesLoading(const CharacterFileTable* table) {
    for (std::size_t i = 0; i < table->entries.size(); ++i) {
        const auto* handle = table->entries[i].handle;
        if (handle && callHandle<int, 0>(handle))
            return 1;
    }
    return 0;
}

void RequestCharacterFiles(CharacterFileTable* table) {
    for (std::size_t i = 0; i < table->entries.size(); ++i) {
        auto& entry = table->entries[i];
        if (entry.path[0] && !entry.handle)
            entry.handle = Common::RequestFile(entry.path, entry.loadFlags, entry.requestFlags);
    }
}

void OpenCharacterFilesImmediate(CharacterFileTable* table) {
    for (std::size_t i = 0; i < table->entries.size(); ++i) {
        auto& entry = table->entries[i];
        if (entry.path[0] && !entry.handle)
            entry.handle = Common::OpenFileImmediate(entry.path);
    }
}

unsigned int SetCharacterFile(CharacterFileTable* table, unsigned int index, const char* path,
                              unsigned int loadFlags, unsigned int requestFlags) {
    const auto count = table->entries.size();
    if (index < static_cast<unsigned int>(count)) {
        ResetCharacterFile(table, index);
        if (path)
            std::strncpy(table->entries[index].path, path, sizeof(CharacterFileEntry::path));
        else
            std::memset(table->entries[index].path, 0, sizeof(CharacterFileEntry::path));
        table->entries[index].loadFlags = loadFlags;
        table->entries[index].requestFlags = requestFlags;
    } else {
        for (auto gap = index - count; gap != 0; --gap)
            AppendCharacterFile(table, nullptr, 0, 0x80);
        AppendCharacterFile(table, path, loadFlags, requestFlags);
    }
    return index;
}

int AppendCharacterFile(CharacterFileTable* table, const char* path,
                        unsigned int loadFlags, unsigned int requestFlags) {
    CharacterFileEntry entry{};
    if (path)
        std::strncpy(entry.path, path, sizeof(entry.path));
    entry.loadFlags = loadFlags;
    entry.requestFlags = requestFlags;
    entry.handle = nullptr;
    table->entries.push_back(entry);
    return static_cast<int>(table->entries.size()) - 1;
}

void ReleaseCharacterFiles(CharacterFileTable* table) {
    releaseFiles(table);
}

void ResetCharacterFile(CharacterFileTable* table, int index) {
    if (index < 0)
        return;
    if (index >= static_cast<int>(table->entries.size()))
        return;
    if (auto* handle = table->entries[index].handle) {
        Common::ReleaseFile(handle);
        table->entries[index].handle = nullptr;
    }
    table->entries[index] = CharacterFileEntry{};
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
