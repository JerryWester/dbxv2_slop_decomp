#include "Game/Common/FileThreadManager.h"
#include "XG/Thread.h"
#include "XG/Heap.h"
#include <cstring>

namespace XG { namespace Game { namespace Common {

// Folded with CAccount::GetUserId: the receiver's unsigned field at +08 is
// FileRequestManager's request capacity (set by InitializeRequests).
unsigned int sub_140043140(const FileRequestManager*);

void FileThreadContext::Cleanup() {
    if (manager)
        Flush();
    manager = nullptr;
    batchSize = 0;
    available = 0;
    used = 0;
    XG_SAFE_DELETE_ARRAY(requests);
    releaseCount = 0;
    XG_SAFE_DELETE_ARRAY(releases);
}

void FileThreadContext::Initialize(FileRequestManager* owner, unsigned int batch_size) {
    Cleanup();
    batchSize = batch_size;
    manager = owner;
    available = 0;
    used = 0;
    requests = XG_NEW FileRequest*[sub_140043140(owner)];
    std::memset(requests, 0, sub_140043140(manager) * sizeof(*requests));
    releaseCount = 0;
    releases = XG_NEW FileRequest*[sub_140043140(manager)];
    std::memset(releases, 0, sub_140043140(manager) * sizeof(*releases));
}

// Observed request receiver ABI; implementation remains in its owning provider.
void sub_1402de860(FileRequest*, void*);

FileThreadManager::FileThreadManager() : monitor20(0), monitor80(0) {
    manager = nullptr;
    count = 0;
    entries = nullptr;
    Cleanup();
}

FileThreadManager::~FileThreadManager() {
    Cleanup();
}

void FileThreadManager::RegisterThread(unsigned long thread_id) {
    MonitorLock lock(monitor20);
    Entry* replacement = XG_NEW Entry[count + 1];
    std::memcpy(replacement, entries, count * sizeof(*entries));
    XG_SAFE_DELETE_ARRAY(entries);
    entries = replacement;
    Entry* entry = entries + count;
    ++count;
    entry->threadID = thread_id;
    entry->context = XG_NEW FileThreadContext;
    entry->context->Initialize(manager, 8);
}

void FileThreadManager::UnregisterThread(unsigned long thread_id) {
    MonitorLock lock(monitor20);
    for (unsigned int i = 0; i < count; ++i) {
        if (entries[i].threadID == thread_id) {
            if (entries[i].context) {
                delete entries[i].context;
                entries[i].context = nullptr;
            }
            Entry* replacement = XG_NEW Entry[count - 1];
            if (i)
                std::memcpy(replacement, entries, i * sizeof(*entries));
            unsigned int tail = count - i - 1;
            if (tail)
                std::memcpy(replacement + i, entries + (i + 1), tail * sizeof(*entries));
            XG_SAFE_DELETE_ARRAY(entries);
            entries = replacement;
            --count;
            break;
        }
    }
}

void FileThreadManager::Flush() {
    for (unsigned int i = 0; i < count; ++i)
        entries[i].context->Flush();
    MonitorLock lock(monitor80);
    fallback.Flush();
}

void FileThreadManager::Cleanup() {
    manager = nullptr;
    fallback.Cleanup();
    for (unsigned int i = 0; i < count; ++i) {
        if (entries[i].context) {
            delete entries[i].context;
            entries[i].context = nullptr;
        }
    }
    XG_SAFE_DELETE_ARRAY(entries);
    count = 0;
}

void FileThreadManager::Initialize(FileRequestManager* owner) {
    Cleanup();
    manager = owner;
    count = 1;
    entries = XG_NEW Entry[1];
    entries[0].threadID = ThreadGetID();
    entries[0].context = XG_NEW FileThreadContext;
    entries[0].context->Initialize(owner, 16);
    fallback.Initialize(owner, 16);
}

FileRequest* FileThreadManager::Request(const char* path, unsigned int flags,
                                      unsigned int request_flags, void* argument,
                                      void* callback) {
    unsigned long thread_id = ThreadGetID();
    for (unsigned int i = 0; i < count; ++i) {
        if (thread_id == entries[i].threadID)
            return entries[i].context->Request(path, flags, request_flags, argument, callback);
    }
    MonitorLock lock(monitor80);
    return fallback.Request(path, flags, request_flags, argument, callback);
}

void FileThreadManager::Release(FileRequest* request, unsigned long long release_stamp) {
    unsigned long thread_id = ThreadGetID();
    for (unsigned int i = 0; i < count; ++i) {
        if (thread_id == entries[i].threadID) {
            FileThreadContext* context = entries[i].context;
            sub_1402de860(request, reinterpret_cast<void*>(release_stamp));
            context->releases[context->releaseCount++] = request;
            return;
        }
    }
    MonitorLock lock(monitor80);
    sub_1402de860(request, reinterpret_cast<void*>(release_stamp));
    fallback.releases[fallback.releaseCount++] = request;
}

} } }
