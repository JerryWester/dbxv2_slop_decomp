#pragma once

#include "Game/Common/FileBind.h"
#include "Game/Common/FileRequestManager.h"
#include "Game/Common/FileThreadManager.h"
#include "Game/Common/IFileSystem.h"
#include "Game/Common/Procedure/ThreadSingle.h"

namespace XG {
namespace Game {
namespace Common {

// Reads files with CRI File System in a thread of its own. The class name is from the RTTI; GUESS:
// all other names.
class FileSystem : public IFileSystem, public Procedure::ThreadSingle {
public:
    // An archive or directory. The game threads ask for a change, the worker does it.
    struct BindEntry {
        FileBind bind;
        int bind_request;    // +0x128, cleared by the worker
        int bind_pending;    // +0x12c, cleared by Update after that
        int unbind_request;  // +0x130
        int unbind_pending;  // +0x134
    };
    // A CRI loader and the request that it reads.
    struct Reader {
        void* loader;
        FileRequest* request;  // +0x08, null when free
        unsigned int size;
        void* buffer;          // +0x18
        int stopped;           // +0x20
    };

    FileSystem();
    ~FileSystem() override { Cleanup(); }

    void Initialize(unsigned int bind_num, unsigned int unk54, unsigned int reader_num, unsigned int unk5c,
                    unsigned int unk60, unsigned int request_num) override;
    int IsInitialized() const override;
    void Cleanup() override;
    void RegisterThread(unsigned long thread_id) override;
    void UnregisterThread(unsigned long thread_id) override;
    unsigned int GetBindNum() const override;
    unsigned int GetUnk54() const override;
    unsigned int GetReaderNum() const override;
    unsigned int GetUnk5c() const override;
    unsigned int GetUnk60() const override;
    unsigned int GetRequestNum() const override;
    void Bind(unsigned int index, const char* path, int type, int priority) override;
    int IsBindPending(unsigned int index) const override;
    int IsBound(unsigned int index) const override;
    void Unbind(unsigned int index) override;
    int IsUnbindPending(unsigned int index) const override;
    int IsUnbound(unsigned int index) const override;
    FileRequest* Request(const char* path, unsigned int flags, unsigned int priority, void* callback,
                         void* context) override;
    FileRequest* OpenImmediate(const char* path, void* callback, void* context) override;
    FileReleaseStamp Release(FileRequest* request) override;
    int Exists(const char* path, unsigned int* size) override;
    void Update() override;
    void Flush() override;
    void* GetBinder() override;
    const void* GetBinder() const override;

    void vf01() override;  // the worker

private:
    unsigned int m_bind_num;             // +0x050
    unsigned int m_unk54;
    unsigned int m_reader_num;           // +0x058
    unsigned int m_unk5c;
    unsigned int m_unk60;
    unsigned int m_request_num;          // +0x064
    void* m_binder;                      // +0x068
    BindEntry* m_binds;                      // +0x070
    Monitor m_bind_monitor;              // +0x078
    Reader* m_readers;                   // +0x0a0
    int m_updated;                       // +0x0a8, no more threads after the first Update
    FileRequestManager m_requests;       // +0x0b0
    FileThreadManager m_threads;         // +0x250
    unsigned long long m_flush_count;    // +0x2f8
    unsigned long long m_released;       // +0x300, the flush whose releases are all done
    unsigned long long m_worker_released;  // +0x308, the same of the worker
    Monitor m_released_monitor;          // +0x310
    Monitor m_worker_monitor;            // +0x338, held by the worker for one round
    int m_initialized;                   // +0x360
};
static_assert(sizeof(FileSystem::BindEntry) == 0x138, "FileSystem::BindEntry size");
static_assert(sizeof(FileSystem::Reader) == 0x28, "FileSystem::Reader size");
static_assert(sizeof(FileSystem) == 0x368, "FileSystem size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
