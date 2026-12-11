#pragma once
#include "Game/Common/FileThreadContext.h"
#include "XG/Monitor.h"

namespace XG { namespace Game { namespace Common {

// Owns registered thread contexts and one separately locked fallback context.
// Names describe observed operations; the complete original API is unknown.
class FileThreadManager {
public:
    FileThreadManager();
    virtual ~FileThreadManager() { Cleanup(); }
    void RegisterThread(unsigned long thread_id);
    void UnregisterThread(unsigned long thread_id);
    void Flush();
    void Cleanup();
    void Initialize(FileRequestManager* owner);
    FileRequest* Request(const char* path, unsigned int flags,
                         unsigned int request_flags, void* argument, void* callback);
    // Numeric release epoch supplied by FileSystem; original API name inferred.
    void Release(FileRequest* request, unsigned long long release_stamp);

    struct Entry {
        unsigned long threadID;
        FileThreadContext* context;
    };
    FileRequestManager* manager;  // +08, borrowed
    unsigned int count;          // +10
    Entry* entries;              // +18, owned
    Monitor monitor20;
    FileThreadContext fallback;  // +48
    Monitor monitor80;
};
static_assert(sizeof(FileThreadManager::Entry) == 0x10, "thread/context entry");
static_assert(sizeof(FileThreadManager) == 0xa8, "observed manager member extent");

} } }
