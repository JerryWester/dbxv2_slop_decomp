#pragma once
#include <cstring>

namespace XG { namespace Game { namespace Common {
class FileRequest;
class FileRequestManager;

// RTTI identifies the 0x38-byte per-thread request cache independently of
// FileThreadManager. Method names and callback parameter spellings are inferred.
class FileThreadContext {
public:
    FileThreadContext() : manager(nullptr), requests(nullptr), releases(nullptr) {
        Cleanup();
    }
    virtual ~FileThreadContext() { Cleanup(); }

    inline void Flush();
    void Cleanup();
    void Initialize(FileRequestManager* owner, unsigned int batch_size);
    inline FileRequest* Request(const char* path, unsigned int flags,
                         unsigned int request_flags, void* argument, void* callback);

    FileRequestManager* manager;       // +08, borrowed
    unsigned int batchSize;            // +10
    unsigned int available;            // +14, reserved entries
    unsigned int used;                 // +18, initialized entries
    FileRequest** requests;            // +20, owned pointer array
    unsigned int releaseCount;         // +28
    FileRequest** releases;            // +30, owned pointer array
};
static_assert(sizeof(FileThreadContext) == 0x38, "observed context allocation");

// Observed receiver ABIs for pending providers. These declarations do not
// recover their implementations, original names or member/free-function scope.
void sub_1402dee00(FileRequestManager*, unsigned int, FileRequest**);
void sub_1402dda20(FileRequestManager*, unsigned int, FileRequest**);
void sub_1402de770(FileRequestManager*, unsigned int, FileRequest**);
void sub_1402de590(FileRequestManager*, unsigned int, FileRequest**);
void sub_1402de370(FileRequest*, const char*, unsigned int, unsigned int, void*, void*);

inline void FileThreadContext::Flush() {
    if (used)
        sub_1402dee00(manager, used, requests);
    unsigned int remaining = available - used;
    if (remaining)
        sub_1402dda20(manager, remaining, requests + used);
    std::memset(requests, 0, available * sizeof(*requests));
    available = 0;
    used = 0;
    if (releaseCount)
        sub_1402de770(manager, releaseCount, releases);
    std::memset(releases, 0, releaseCount * sizeof(*releases));
    releaseCount = 0;
}

inline FileRequest* FileThreadContext::Request(const char* path, unsigned int flags,
                                      unsigned int request_flags, void* argument,
                                      void* callback) {
    if (used >= available) {
        sub_1402de590(manager, batchSize, requests + used);
        available += batchSize;
    }
    FileRequest* request = requests[used];
    sub_1402de370(request, path, flags, request_flags, argument, callback);
    ++used;
    return request;
}

} } }
