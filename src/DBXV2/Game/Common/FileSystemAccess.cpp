#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Common {

using Battle::CharacterFileHandle;

namespace {

struct FileSystemMethods {
    void* earlierMethods[17];
    CharacterFileHandle* (*request)(IFileSystem*, const char*, unsigned int, unsigned int, void*, void*);
    CharacterFileHandle* (*openImmediate)(IFileSystem*, const char*, unsigned int, unsigned int);
    void* (*release)(IFileSystem*, void**, CharacterFileHandle*);
};

__forceinline const FileSystemMethods* fileSystemMethods(IFileSystem* system) {
    return *reinterpret_cast<const FileSystemMethods* const*>(system);
}

}  // namespace

CharacterFileHandle* RequestFile(const char* path, unsigned int loadFlags, unsigned int requestFlags) {
    auto* system = g_fileSystem;
    return fileSystemMethods(system)->request(system, path, loadFlags, requestFlags, nullptr, nullptr);
}

CharacterFileHandle* OpenFileImmediate(const char* path) {
    auto* system = g_fileSystem;
    return fileSystemMethods(system)->openImmediate(system, path, 0, 0);
}

void ReleaseFile(CharacterFileHandle* handle) {
    auto* system = g_fileSystem;
    void* completion;
    fileSystemMethods(system)->release(system, &completion, handle);
}

IFileSystem* GetFileSystem() { return g_fileSystem; }
int HasFileSystem() { return g_fileSystem != nullptr; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
