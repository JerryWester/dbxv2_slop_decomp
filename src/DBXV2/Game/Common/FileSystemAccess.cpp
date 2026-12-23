#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FileSystem.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"

namespace XG {
namespace Game {
namespace Common {

using Battle::CharacterFileHandle;

// The callers know a request by the class that has the same table. GUESS: that both are one class.
static inline CharacterFileHandle* ToHandle(FileRequest* request) {
    return reinterpret_cast<CharacterFileHandle*>(request);
}

void CreateFileSystem() {
    if (g_fileSystem != nullptr) {
        delete g_fileSystem;
        g_fileSystem = nullptr;
    }
    g_fileSystem = XG_NEW FileSystem();
}

void DestroyFileSystem() {
    if (g_fileSystem != nullptr) {
        delete g_fileSystem;
        g_fileSystem = nullptr;
    }
}

CharacterFileHandle* RequestFile(const char* path, unsigned int loadFlags, unsigned int requestFlags) {
    return ToHandle(g_fileSystem->Request(path, loadFlags, requestFlags, nullptr, nullptr));
}

CharacterFileHandle* OpenFileImmediate(const char* path) {
    return ToHandle(g_fileSystem->OpenImmediate(path, nullptr, nullptr));
}

void ReleaseFile(CharacterFileHandle* handle) {
    g_fileSystem->Release(reinterpret_cast<FileRequest*>(handle));
}

IFileSystem* GetFileSystem() { return g_fileSystem; }

int FileExists(const char* path) { return g_fileSystem->Exists(path, nullptr); }

int HasFileSystem() { return g_fileSystem != nullptr; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
