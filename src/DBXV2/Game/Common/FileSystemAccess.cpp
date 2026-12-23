#include "Game/Common/FileSystemAccess.h"
#include "XG/Heap.h"
#include "XG/HeapManager.h"

namespace XG {
namespace Game {
namespace Common {

using Battle::CharacterFileHandle;

// What a released handle leaves behind; the callers here ignore it.
struct FileReleaseResult {
    FileReleaseResult(const FileReleaseResult& other);
    void* unknown00;
};

// GUESS: names. The slots that are used here.
class IFileSystem {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual CharacterFileHandle* Request(const char* path, unsigned int load_flags, unsigned int request_flags,
                                         void* callback, void* context) = 0;  // +0x88
    virtual CharacterFileHandle* OpenImmediate(const char* path, unsigned int load_flags,
                                               unsigned int request_flags) = 0;  // +0x90
    virtual FileReleaseResult Release(CharacterFileHandle* handle) = 0;        // +0x98
    virtual int Exists(const char* path, int unknown) = 0;                     // +0xa0
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual ~IFileSystem() {}                                                  // +0xc8
};

// Only the constructor and the size are used here.
class FileSystem : public IFileSystem {
public:
    FileSystem();  // 0x1402df010
    void vf00() override;
    void vf01() override;
    void vf02() override;
    void vf03() override;
    void vf04() override;
    void vf05() override;
    void vf06() override;
    void vf07() override;
    void vf08() override;
    void vf09() override;
    void vf10() override;
    void vf11() override;
    void vf12() override;
    void vf13() override;
    void vf14() override;
    void vf15() override;
    void vf16() override;
    CharacterFileHandle* Request(const char* path, unsigned int load_flags, unsigned int request_flags,
                                  void* callback, void* context) override;
    CharacterFileHandle* OpenImmediate(const char* path, unsigned int load_flags,
                                  unsigned int request_flags) override;
    FileReleaseResult Release(CharacterFileHandle* handle) override;
    int Exists(const char* path, int unknown) override;
    void vf21() override;
    void vf22() override;
    void vf23() override;
    void vf24() override;
    ~FileSystem() override;

private:
    char m_opaque[0x360];
};
static_assert(sizeof(FileSystem) == 0x368, "allocation size");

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
    return g_fileSystem->Request(path, loadFlags, requestFlags, nullptr, nullptr);
}

CharacterFileHandle* OpenFileImmediate(const char* path) {
    return g_fileSystem->OpenImmediate(path, 0, 0);
}

void ReleaseFile(CharacterFileHandle* handle) {
    g_fileSystem->Release(handle);
}

IFileSystem* GetFileSystem() { return g_fileSystem; }

int FileExists(const char* path) { return g_fileSystem->Exists(path, 0); }

int HasFileSystem() { return g_fileSystem != nullptr; }

}  // namespace Common
}  // namespace Game
}  // namespace XG
