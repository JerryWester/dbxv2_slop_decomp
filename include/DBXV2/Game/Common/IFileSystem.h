#pragma once

namespace XG { namespace Game { namespace Common {
class FileRequest;

// Working eight-byte return record. The external converting constructor is
// observed at 0x14007e2f0; the original type/name remains unknown. MSVC returns
// this non-POD value through hidden storage, without invented copy/destructor work.
struct FileReleaseStamp {
    explicit FileReleaseStamp(unsigned long long value);
    unsigned long long value;
};
static_assert(sizeof(FileReleaseStamp) == 8, "observed release-result storage");

// Slot order and receiver ABIs follow FileSystem's tables/callers. Operation
// names and unexposed parameter roles remain inferred; this is a partial API.
class IFileSystem {
public:
    virtual void Initialize(unsigned int, unsigned int, unsigned int,
                            unsigned int, unsigned int, unsigned int) = 0;
    virtual int IsInitialized() const = 0;
    virtual void Cleanup() = 0;
    virtual void RegisterThread(unsigned long thread_id) = 0;
    virtual void UnregisterThread(unsigned long thread_id) = 0;
    virtual unsigned int GetEntryCount() const = 0;
    virtual unsigned int GetConfig54() const = 0;
    virtual unsigned int GetReaderCount() const = 0;
    virtual unsigned int GetConfig5c() const = 0;
    virtual unsigned int GetConfig60() const = 0;
    virtual unsigned int GetRequestCount() const = 0;
    virtual void BeginEntry(unsigned int index, void* input,
                            unsigned int flags, unsigned int argument) = 0;
    virtual unsigned int GetEntryPending(unsigned int index) const = 0;
    virtual int IsEntryComplete(unsigned int index) const = 0;
    virtual void ReleaseEntry(unsigned int index) = 0;
    virtual unsigned int GetEntryReleasePending(unsigned int index) const = 0;
    virtual int IsEntryReleased(unsigned int index) const = 0;
    virtual FileRequest* Request(const char* path, unsigned int flags,
                                 unsigned int priority, void* completion, void* context) = 0;
    virtual FileRequest* OpenImmediate(const char* path, void* completion, void* context) = 0;
    virtual FileReleaseStamp Release(FileRequest* request) = 0;
    virtual int Exists(const char* path, unsigned int* size) = 0;
    virtual void Update() = 0;
    virtual void Flush() = 0;
    virtual void* GetBinder() = 0;
    virtual const void* GetBinder() const = 0;
    virtual ~IFileSystem() {}
};
static_assert(sizeof(IFileSystem) == 8, "primary interface root");
} } }
