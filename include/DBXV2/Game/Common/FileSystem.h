#pragma once
#include "Game/Common/IFileSystem.h"
#include "Game/Common/Procedure/ThreadSingle.h"
#include "Game/Common/FileRequestManager.h"
#include "Game/Common/FileThreadManager.h"

namespace XG { namespace Game { namespace Common {

// Observed array view only. The prefix and entry lifetime providers remain
// external; no middleware implementation or complete entry layout is recovered.
struct alignas(8) FileSystemEntryView {
    unsigned char opaque[0x128];
    unsigned int operation128;
    unsigned int pending12c;
    unsigned int operation130;
    unsigned int pending134;
};
static_assert(sizeof(FileSystemEntryView) == 0x138, "observed entry stride");

struct FileSystemReaderView {
    void* service;
    FileRequest* request;
    unsigned int size;
    unsigned int padding14;
    void* buffer;
    unsigned int cancel20;
    unsigned int padding24;
};
static_assert(sizeof(FileSystemReaderView) == 0x28, "observed reader stride");

class FileSystem : public IFileSystem, public Procedure::ThreadSingle {
public:
    FileSystem();
    ~FileSystem() override { Cleanup(); }
    void Initialize(unsigned int, unsigned int, unsigned int,
                    unsigned int, unsigned int, unsigned int) override;
    int IsInitialized() const override;
    void Cleanup() override;
    void RegisterThread(unsigned long thread_id) override;
    void UnregisterThread(unsigned long thread_id) override;
    unsigned int GetEntryCount() const override;
    unsigned int GetConfig54() const override;
    unsigned int GetReaderCount() const override;
    unsigned int GetConfig5c() const override;
    unsigned int GetConfig60() const override;
    unsigned int GetRequestCount() const override;
    void BeginEntry(unsigned int index, void* input,
                    unsigned int flags, unsigned int argument) override;
    unsigned int GetEntryPending(unsigned int index) const override;
    int IsEntryComplete(unsigned int index) const override;
    void ReleaseEntry(unsigned int index) override;
    unsigned int GetEntryReleasePending(unsigned int index) const override;
    int IsEntryReleased(unsigned int index) const override;
    FileRequest* Request(const char* path, unsigned int flags, unsigned int priority,
                         void* completion, void* context) override;
    FileRequest* OpenImmediate(const char* path, void* completion, void* context) override;
    FileReleaseStamp Release(FileRequest* request) override;
    int Exists(const char* path, unsigned int* size) override;
    void Update() override;
    void Flush() override;
    void* GetBinder() override;
    const void* GetBinder() const override;
    void vf01() override;  // ThreadSingle worker; incoming this is its +8 base.

    unsigned int entryCount50;
    unsigned int config54;
    unsigned int readerCount58;
    unsigned int config5c;
    unsigned int config60;
    unsigned int requestCount64;
    void* binder68;
    FileSystemEntryView* entries70;
    Monitor monitor78;
    FileSystemReaderView* readersA0;
    unsigned int registrationClosedA8;
    FileRequestManager requestsB0;
    FileThreadManager threads250;
    unsigned long long epoch2f8;
    unsigned long long completed300;
    unsigned long long workerCompleted308;
    Monitor monitor310;
    Monitor monitor338;
    int initialized360;
};
static_assert(sizeof(FileSystem) == 0x368, "reviewed owner working extent");
} } }
