#include "Game/Common/FileSystem.h"
#include "Game/Common/FileRequest.h"
#include "XG/Heap.h"
#include <cstddef>
#include <intrin.h>

namespace XG { namespace Game { namespace Common {

// Observed external receiver ABIs only. Entry lifetime ownership is under #772;
// all CRI/CRT implementations remain external and receive no matching credit.
void sub_1402dcd00(FileSystemEntryView*, void*, void*, unsigned int, unsigned int);
int sub_1402dcc80(const FileSystemEntryView*);
int sub_1402dccd0(const FileSystemEntryView*);
struct BinderFileInfoView {
    unsigned char opaque[0x20];
    unsigned int size;
    unsigned char opaqueTail[0xc];
};
static_assert(sizeof(BinderFileInfoView) == 0x30, "caller-observed file-info extent");
int sub_140a0e964(void*, const char*, BinderFileInfoView*, int*);
void* sub_140a147ec(void*, const char*, const char*);
unsigned long long sub_140a1476c(void*);
unsigned long long sub_140a149c4(void*, unsigned long long, void*, unsigned long long);
void sub_140a14690(void*);

static_assert(offsetof(FileSystem, entryCount50) == 0x50, "configuration offset");
static_assert(offsetof(FileSystem, requestsB0) == 0xb0, "request manager offset");
static_assert(offsetof(FileSystem, threads250) == 0x250, "thread manager offset");
static_assert(offsetof(FileSystem, epoch2f8) == 0x2f8, "release epoch offset");
static_assert(offsetof(FileSystem, monitor310) == 0x310, "completion monitor offset");
static_assert(offsetof(FileSystem, initialized360) == 0x360, "initialized state offset");

FileSystem::FileSystem() : monitor78(0), monitor310(0), monitor338(0) {
    entryCount50 = 0;
    config54 = 0;
    readerCount58 = 0;
    config5c = 0;
    config60 = 0;
    requestCount64 = 0;
    binder68 = nullptr;
    entries70 = nullptr;
    readersA0 = nullptr;
    registrationClosedA8 = 0;
    epoch2f8 = 1;
    completed300 = 0;
    workerCompleted308 = 0;
    initialized360 = 0;
}

int FileSystem::IsInitialized() const { return initialized360; }
void FileSystem::RegisterThread(unsigned long thread_id) {
    if (initialized360 && !registrationClosedA8)
        threads250.RegisterThread(thread_id);
}
void FileSystem::UnregisterThread(unsigned long thread_id) {
    if (initialized360 && !registrationClosedA8)
        threads250.UnregisterThread(thread_id);
}
unsigned int FileSystem::GetEntryCount() const { return entryCount50; }
unsigned int FileSystem::GetConfig54() const { return config54; }
unsigned int FileSystem::GetReaderCount() const { return readerCount58; }
unsigned int FileSystem::GetConfig5c() const { return config5c; }
unsigned int FileSystem::GetConfig60() const { return config60; }
unsigned int FileSystem::GetRequestCount() const { return requestCount64; }

void FileSystem::BeginEntry(unsigned int index, void* input,
                            unsigned int flags, unsigned int argument) {
    monitor78.Lock();
    FileSystemEntryView* entry = &entries70[index];
    sub_1402dcd00(entry, binder68, input, flags, argument);
    entry->operation128 = 1;
    entry->pending12c = 1;
    monitor78.Unlock();
}
unsigned int FileSystem::GetEntryPending(unsigned int index) const {
    return entries70[index].pending12c;
}
int FileSystem::IsEntryComplete(unsigned int index) const {
    FileSystemEntryView* entry = &entries70[index];
    if (!entry->pending12c && sub_1402dcc80(entry))
        return 1;
    return 0;
}
void FileSystem::ReleaseEntry(unsigned int index) {
    monitor78.Lock();
    FileSystemEntryView* entry = &entries70[index];
    entry->operation130 = 1;
    entry->pending134 = 1;
    monitor78.Unlock();
}
unsigned int FileSystem::GetEntryReleasePending(unsigned int index) const {
    return entries70[index].pending134;
}
int FileSystem::IsEntryReleased(unsigned int index) const {
    FileSystemEntryView* entry = &entries70[index];
    if (!entry->pending134 && sub_1402dccd0(entry))
        return 1;
    return 0;
}
FileRequest* FileSystem::Request(const char* path, unsigned int flags, unsigned int priority,
                                void* completion, void* context) {
    return threads250.Request(path, flags, priority, completion, context);
}
FileRequest* FileSystem::OpenImmediate(const char* path, void* completion, void* context) {
    void* stream = sub_140a147ec(binder68, path, "r");
    if (!stream)
        return nullptr;
    unsigned long long length = sub_140a1476c(stream);
    if (length > 0xffffffffULL) {
        sub_140a14690(stream);
        return nullptr;
    }
    void* data = XG::HeapAlloc(nullptr, -1, path, static_cast<unsigned int>(length), 16);
    if (!data) {
        sub_140a14690(stream);
        return nullptr;
    }
    unsigned long long read = sub_140a149c4(stream, length, data, length);
    sub_140a14690(stream);
    if (read != length) {
        XG::HeapFree(data);
        return nullptr;
    }
    FileRequest* request;
    sub_1402ddcd0(&requestsB0, &request);
    sub_1402de370(request, path, 0, 0, completion, context);
    sub_1402de660(request, data, static_cast<unsigned int>(length));
    return request;
}
FileReleaseStamp FileSystem::Release(FileRequest* request) {
    if (request)
        threads250.Release(request, epoch2f8);
    return FileReleaseStamp(epoch2f8);
}
int FileSystem::Exists(const char* path, unsigned int* size) {
    if (size)
        *size = 0;
    BinderFileInfoView info;
    int found;
    if (sub_140a0e964(binder68, path, &info, &found) == 0 && found) {
        if (size)
            *size = info.size;
        return 1;
    }
    return 0;
}
void FileSystem::Update() {
    if (!IsInitialized())
        return;
    registrationClosedA8 = 1;
    monitor78.Lock();
    for (unsigned int i = 0; i < entryCount50; ++i) {
        FileSystemEntryView* entry = &entries70[i];
        if (entry->pending12c && !entry->operation128)
            entry->pending12c = 0;
        if (entry->pending134 && !entry->operation130)
            entry->pending134 = 0;
    }
    monitor78.Unlock();
    sub_1402ddc10(&requestsB0);
    monitor310.Lock();
    completed300 = workerCompleted308;
    monitor310.Unlock();
}
void FileSystem::Flush() {
    if (IsInitialized()) {
        threads250.Flush();
        _InterlockedIncrement64(reinterpret_cast<volatile __int64*>(&epoch2f8));
    }
}
void* FileSystem::GetBinder() { return binder68; }
const void* FileSystem::GetBinder() const { return binder68; }

// Initialize/Cleanup/worker remain explicit external game definitions at their
// claimed addresses until entry-lifetime and service contracts are resolved.
} } }
