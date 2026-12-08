#include "Game/Common/FileSystemAccess.h"

namespace XG {
namespace Game {
namespace Common {

using Battle::CharacterFileHandle;

namespace {

template <typename Method>
__forceinline Method fileSystemMethod(IFileSystem* system, unsigned int slot) {
    const auto* methods = *reinterpret_cast<const Method* const*>(system);
    return methods[slot];
}

}  // namespace

CharacterFileHandle* RequestFile(const char* path, unsigned int loadFlags, unsigned int requestFlags) {
    using Method = CharacterFileHandle* (*)(IFileSystem*, const char*, unsigned int, unsigned int, void*, void*);
    return fileSystemMethod<Method>(g_fileSystem, 17)(g_fileSystem, path, loadFlags, requestFlags, nullptr, nullptr);
}

CharacterFileHandle* OpenFileImmediate(const char* path) {
    using Method = CharacterFileHandle* (*)(IFileSystem*, const char*, unsigned int, unsigned int);
    return fileSystemMethod<Method>(g_fileSystem, 18)(g_fileSystem, path, 0, 0);
}

void ReleaseFile(CharacterFileHandle* handle) {
    using Method = void* (*)(IFileSystem*, void**, CharacterFileHandle*);
    void* completion;
    fileSystemMethod<Method>(g_fileSystem, 19)(g_fileSystem, &completion, handle);
}

IFileSystem* GetFileSystem() { return g_fileSystem; }
int HasFileSystem() { return g_fileSystem != nullptr; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
