#pragma once

namespace XG {
namespace Game {
namespace Common {

class FileRequest;

// What Release returns: the count of the flushes at that time. GUESS: names. It comes back through
// memory, so it has a constructor.
struct FileReleaseStamp {
    explicit FileReleaseStamp(unsigned long long value_);  // 0x14007e2f0

    unsigned long long value;
};
static_assert(sizeof(FileReleaseStamp) == 8, "FileReleaseStamp size");

// The slots follow the tables of the game. GUESS: all names of the methods and parameters.
class IFileSystem {
public:
    virtual void Initialize(unsigned int bind_num, unsigned int unk54, unsigned int reader_num, unsigned int unk5c,
                            unsigned int unk60, unsigned int request_num) = 0;
    virtual int IsInitialized() const = 0;
    virtual void Cleanup() = 0;
    virtual void RegisterThread(unsigned long thread_id) = 0;
    virtual void UnregisterThread(unsigned long thread_id) = 0;
    virtual unsigned int GetBindNum() const = 0;
    virtual unsigned int GetUnk54() const = 0;
    virtual unsigned int GetReaderNum() const = 0;
    virtual unsigned int GetUnk5c() const = 0;
    virtual unsigned int GetUnk60() const = 0;
    virtual unsigned int GetRequestNum() const = 0;
    virtual void Bind(unsigned int index, const char* path, int type, int priority) = 0;
    virtual int IsBindPending(unsigned int index) const = 0;
    virtual int IsBound(unsigned int index) const = 0;
    virtual void Unbind(unsigned int index) = 0;
    virtual int IsUnbindPending(unsigned int index) const = 0;
    virtual int IsUnbound(unsigned int index) const = 0;
    virtual FileRequest* Request(const char* path, unsigned int flags, unsigned int priority, void* callback,
                                 void* context) = 0;
    virtual FileRequest* OpenImmediate(const char* path, void* callback, void* context) = 0;
    virtual FileReleaseStamp Release(FileRequest* request) = 0;
    virtual int Exists(const char* path, unsigned int* size) = 0;
    virtual void Update() = 0;
    virtual void Flush() = 0;
    virtual void* GetBinder() = 0;
    virtual const void* GetBinder() const = 0;
    virtual ~IFileSystem() {}
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
