// XG::Game::Common::FileSystem: files read by a thread with CRI File System.
#include "Game/Common/FileSystem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <list>

#include "Game/Common/FileRequest.h"
#include "XG/Heap.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

// CRI File System. GUESS from the arguments: SetUserMalloc, SetUserFree, Initialize, Finalize and so on.
extern "C" {
struct CriFsConfig {
    int thread_model;
    int binder_num;
    int loader_num;
    int group_loader_num;
    int stdio_num;
    int installer_num;
    int bind_num;
    int file_num;
    int path_size;
    unsigned int version;
    int unk28;
};
struct CriFsFileInfo {
    char unk00[0x20];
    unsigned int size;  // +0x20
    int unk24[3];
};
int sub_140a1289c(void* (*allocate)(void*, unsigned int), void* object);
int sub_140a12888(void (*release)(void*, void*), void* object);
int sub_140a1258c(const CriFsConfig* config, void* work, int work_size);
int sub_140a123d8();
int sub_140a12878(int (*select)(const char*, int*, void**));
int sub_140a124d4(void** io);
void sub_140a0f9b4(void*, void*, void*);
void sub_140a039f0(void*);
int sub_140a0e70c(void** binder);
int sub_140a0e810(void* binder);
int sub_140a0e964(void* binder, const char* path, CriFsFileInfo* info, int* found);
int sub_140a12e00(void** loader);
int sub_140a12e14(void* loader);
int sub_140a13310(void* loader, void* binder, const char* path, long long offset, long long size, void* buffer,
                  long long buffer_size);
int sub_140a1320c(void* loader, int* status);
int sub_140a13578(void* loader);
void* sub_140a147ec(void* binder, const char* path, const char* mode);
long long sub_140a1476c(void* file);
long long sub_140a149c4(void* file, long long size, void* buffer, long long buffer_size);
void sub_140a14690(void* file);
}

// The integrity check of the game data. Not part of this unit and not read: is the file on the list, and are
// its contents the shipped ones.
bool sub_1402e23a0(const char* path);
bool sub_1402e27b0(const char* path, const void* data, unsigned int size);

namespace XG {
namespace Game {
namespace Common {

// Members of FileRequestManager and FileRequest that are not written yet.
void sub_1402dede0(FileRequestManager* manager, FileRequest* request);
void sub_1402de580(FileRequestManager* manager);
void sub_1402ddb20(FileRequestManager* manager, FileRequest* request);
void sub_1402ddd90(FileRequestManager* manager, FileRequest* request);
FileRequest* sub_1402de090(FileRequestManager* manager);
int sub_1402de350(const FileRequest* request);
int sub_1402de360(const FileRequest* request);
void sub_1402de630(FileRequest* request);

namespace {

const int kLoaderLoading = 1;
const int kLoaderError = 3;

}  // namespace

void* AllocateFile(void*, unsigned int size) {
    return HeapAlloc(nullptr, -1, "CriFs", size, 16);
}

void ReleaseFile(void*, void* memory) {
    HeapFree(memory);
}

int SelectFileIo(const char*, int* device, void** io) {
    *device = 0;
    sub_140a124d4(io);
    return 0;
}

#define BROKEN_FILE_TEXT                                                                                   \
    "Some of the game data may be corrupted.\nUse \"VERIFY INTEGRITY OF GAME CACHE\" in Steam Client.\n\n" \
    "Path: %s"

template <class T>
static inline void ReleaseList(std::list<T>& values) {
    std::list<T>().swap(values);
}

void ReleaseRequestData(const void* data) {
    HeapFree(const_cast<void*>(data));
}

FileSystem::FileSystem() : m_bind_monitor(0), m_released_monitor(0), m_worker_monitor(0) {
    m_bind_num = 0;
    m_unk54 = 0;
    m_reader_num = 0;
    m_unk5c = 0;
    m_unk60 = 0;
    m_request_num = 0;
    m_binder = nullptr;
    m_binds = nullptr;
    m_readers = nullptr;
    m_updated = 0;
    m_flush_count = 1;
    m_released = 0;
    m_worker_released = 0;
    m_initialized = 0;
}

void FileSystem::Initialize(unsigned int bind_num, unsigned int unk54, unsigned int reader_num, unsigned int unk5c,
                            unsigned int unk60, unsigned int request_num) {
    Cleanup();
    m_bind_num = bind_num;
    m_unk54 = unk54;
    m_reader_num = reader_num;
    m_unk5c = unk5c;
    m_unk60 = unk60;
    m_request_num = request_num;

    sub_140a1289c(AllocateFile, nullptr);
    sub_140a12888(ReleaseFile, nullptr);
    CriFsConfig config;
    config.version = 0x2792100;
    config.unk28 = 0;
    config.thread_model = 0;
    config.binder_num = 1;
    // One loader for each reader; the rest is what CRI File System needs besides. GUESS
    const unsigned int loader_num = reader_num + unk5c;
    config.loader_num = loader_num + (unk60 + 1);
    config.group_loader_num = 0;
    config.stdio_num = unk60;
    config.installer_num = 0;
    config.bind_num = bind_num + unk54;
    config.file_num = loader_num + (unk60 + 1) * 2;
    config.path_size = 0x100;
    sub_140a1258c(&config, nullptr, 0);
    sub_140a12878(SelectFileIo);
    sub_140a0e70c(&m_binder);

    m_binds = new (nullptr, -1, nullptr) BindEntry[m_bind_num];
    for (unsigned int i = 0; i < m_bind_num; ++i) {
        m_binds[i].bind_request = 0;
        m_binds[i].bind_pending = 0;
        m_binds[i].unbind_request = 0;
        m_binds[i].unbind_pending = 0;
    }
    m_readers = new (nullptr, -1, nullptr) Reader[m_reader_num];
    for (unsigned int i = 0; i < m_reader_num; ++i) {
        sub_140a12e00(&m_readers[i].loader);
        m_readers[i].request = nullptr;
        m_readers[i].size = 0;
        m_readers[i].buffer = nullptr;
        m_readers[i].stopped = 0;
    }
    m_updated = 0;
    m_requests.InitializeRequests(m_request_num);
    m_threads.Initialize(&m_requests);
    m_flush_count = 1;
    m_released = 0;
    m_worker_released = 0;
    Start(static_cast<ThreadPriority>(3), 0x4000);
    m_initialized = 1;
}

int FileSystem::IsInitialized() const {
    return m_initialized;
}

void FileSystem::Cleanup() {
    if (!m_initialized) return;
    Stop();
    m_threads.Cleanup();
    m_requests.Cleanup();
    sub_140a039f0(nullptr);
    for (unsigned int i = 0; i < m_reader_num; ++i) {
        if (m_readers[i].loader) {
            sub_140a12e14(m_readers[i].loader);
            m_readers[i].loader = nullptr;
        }
        if (m_readers[i].buffer) HeapFree(m_readers[i].buffer);
    }
    if (m_readers) {
        delete[] m_readers;
        m_readers = nullptr;
    }
    if (m_binds) {
        delete[] m_binds;
        m_binds = nullptr;
    }
    if (m_binder) {
        sub_140a0e810(m_binder);
        m_binder = nullptr;
    }
    sub_140a123d8();
    sub_140a1289c(nullptr, nullptr);
    sub_140a12888(nullptr, nullptr);
    sub_140a0f9b4(nullptr, nullptr, nullptr);
    m_bind_num = 0;
    m_unk54 = 0;
    m_reader_num = 0;
    m_unk5c = 0;
    m_unk60 = 0;
    m_request_num = 0;
    m_flush_count = 1;
    m_released = 0;
    m_worker_released = 0;
    m_initialized = 0;
}

void FileSystem::RegisterThread(unsigned long thread_id) {
    if (m_initialized && !m_updated) m_threads.RegisterThread(thread_id);
}

void FileSystem::UnregisterThread(unsigned long thread_id) {
    if (m_initialized && !m_updated) m_threads.UnregisterThread(thread_id);
}

unsigned int FileSystem::GetBindNum() const { return m_bind_num; }
unsigned int FileSystem::GetUnk54() const { return m_unk54; }
unsigned int FileSystem::GetReaderNum() const { return m_reader_num; }
unsigned int FileSystem::GetUnk5c() const { return m_unk5c; }
unsigned int FileSystem::GetUnk60() const { return m_unk60; }
unsigned int FileSystem::GetRequestNum() const { return m_request_num; }

void FileSystem::Bind(unsigned int index, const char* path, int type, int priority) {
    m_bind_monitor.Lock();
    BindEntry* entry = &m_binds[index];
    entry->bind.Setup(m_binder, path, type, priority);
    entry->bind_request = 1;
    entry->bind_pending = 1;
    m_bind_monitor.Unlock();
}

int FileSystem::IsBindPending(unsigned int index) const {
    return m_binds[index].bind_pending;
}

int FileSystem::IsBound(unsigned int index) const {
    const BindEntry* entry = &m_binds[index];
    if (!entry->bind_pending && entry->bind.IsCompleted()) return 1;
    return 0;
}

void FileSystem::Unbind(unsigned int index) {
    m_bind_monitor.Lock();
    BindEntry* entry = &m_binds[index];
    entry->unbind_request = 1;
    entry->unbind_pending = 1;
    m_bind_monitor.Unlock();
}

int FileSystem::IsUnbindPending(unsigned int index) const {
    return m_binds[index].unbind_pending;
}

int FileSystem::IsUnbound(unsigned int index) const {
    const BindEntry* entry = &m_binds[index];
    if (!entry->unbind_pending && entry->bind.IsIdle()) return 1;
    return 0;
}

FileRequest* FileSystem::Request(const char* path, unsigned int flags, unsigned int priority, void* callback,
                                 void* context) {
    return m_threads.Request(path, flags, priority, callback, context);
}

// Reads the whole file in the thread of the caller.
FileRequest* FileSystem::OpenImmediate(const char* path, void* callback, void* context) {
    void* file = sub_140a147ec(m_binder, path, "r");
    if (!file) return nullptr;
    unsigned long long size = sub_140a1476c(file);
    if (size > 0xffffffffull) {
        sub_140a14690(file);
        return nullptr;
    }
    void* data = HeapAlloc(nullptr, -1, path, static_cast<unsigned int>(size), 16);
    if (!data) {
        sub_140a14690(file);
        return nullptr;
    }
    unsigned long long read = sub_140a149c4(file, size, data, size);
    sub_140a14690(file);
    if (read != size) {
        HeapFree(data);
        return nullptr;
    }
    FileRequest* request;
    sub_1402ddcd0(&m_requests, &request);
    sub_1402de370(request, path, 0, 0, callback, context);
    sub_1402de660(request, data, static_cast<unsigned int>(size));
    return request;
}

FileReleaseStamp FileSystem::Release(FileRequest* request) {
    if (request) m_threads.Release(request, m_flush_count);
    return FileReleaseStamp(m_flush_count);
}

int FileSystem::Exists(const char* path, unsigned int* size) {
    if (size) *size = 0;
    CriFsFileInfo info;
    int found;
    if (sub_140a0e964(m_binder, path, &info, &found) == 0 && found) {
        if (size) *size = info.size;
        return 1;
    }
    return 0;
}

void FileSystem::Update() {
    if (!IsInitialized()) return;
    m_updated = 1;
    m_bind_monitor.Lock();
    for (unsigned int i = 0; i < m_bind_num; ++i) {
        BindEntry* entry = &m_binds[i];
        if (entry->bind_pending && !entry->bind_request) entry->bind_pending = 0;
        if (entry->unbind_pending && !entry->unbind_request) entry->unbind_pending = 0;
    }
    m_bind_monitor.Unlock();
    sub_1402ddc10(&m_requests);
    m_released_monitor.Lock();
    m_released = m_worker_released;
    m_released_monitor.Unlock();
}

void FileSystem::Flush() {
    if (!IsInitialized()) return;
    m_threads.Flush();
    InterlockedIncrement64(reinterpret_cast<volatile LONG64*>(&m_flush_count));
}

void* FileSystem::GetBinder() { return m_binder; }
const void* FileSystem::GetBinder() const { return m_binder; }

void FileSystem::vf01() {
    // A bit for each entry of m_binds.
    unsigned int flag_size = (m_bind_num + 7) / 8;
    if (!flag_size) flag_size = 1;
    unsigned char* bind_flags = new (nullptr, -1, nullptr) unsigned char[flag_size];
    unsigned char* unbind_flags = new (nullptr, -1, nullptr) unsigned char[flag_size];
    memset(bind_flags, 0, flag_size);
    memset(unbind_flags, 0, flag_size);

    while (!IsStop()) {
        m_worker_monitor.Lock();
        sub_1402dd760(&m_requests);

        // Takes back what the game released, up to the first file that is still read.
        m_released_monitor.Lock();
        unsigned long long released = m_worker_released;
        m_released_monitor.Unlock();
        sub_1402de570(&m_requests);
        std::list<FileRequest*>& releases = *sub_1402de050(&m_requests);
        const auto end = releases.end();
        std::list<FileRequest*>::iterator next;
        for (auto it = releases.begin(); it != end; it = next) {
            next = it;
            ++next;
            for (unsigned int i = 0; i < m_reader_num; ++i) {
                Reader* reader = &m_readers[i];
                if (reader->request == *it) {
                    if (!sub_1402de360(reader->request) && !reader->stopped) {
                        sub_140a13578(reader->loader);
                        reader->stopped = 1;
                    }
                    goto end_of_releases;
                }
            }
            released = sub_1402de080(*it);
            sub_1402dede0(&m_requests, *it);
            releases.erase(it);
            if (next != end) released = sub_1402de080(*next) - 1;
        }
    end_of_releases:
        sub_1402de580(&m_requests);
        m_released_monitor.Lock();
        m_worker_released = released;
        m_released_monitor.Unlock();

        int loading = 0;
        for (unsigned int i = 0; i < m_reader_num; ++i) {
            Reader* reader = &m_readers[i];
            if (!reader->request) continue;
            int status;
            sub_140a1320c(reader->loader, &status);
            if (status == kLoaderError) {
                sub_1402de630(reader->request);
                reader->size = 0;
                HeapFree(reader->buffer);
                reader->buffer = nullptr;
                sub_1402ddb20(&m_requests, reader->request);
                reader->request = nullptr;
            } else if (status != kLoaderLoading) {
                if (sub_1402e23a0(reader->request->GetPathBuffer()) &&
                    !sub_1402e27b0(reader->request->GetPathBuffer(), reader->buffer, reader->size)) {
                    char text[0x400];
                    sprintf_s(text, BROKEN_FILE_TEXT, reader->request->GetPathBuffer());
                    MessageBoxA(nullptr, text, "Error", MB_ICONERROR);
                    exit(1);
                }
                sub_1402de660(reader->request, reader->buffer, reader->size);
                reader->size = 0;
                reader->buffer = nullptr;
                sub_1402ddb20(&m_requests, reader->request);
                reader->request = nullptr;
            } else {
                loading = 1;
            }
        }

        for (unsigned int i = 0; i < m_bind_num; ++i) m_binds[i].bind.Update();
        int changed = 0;
        memset(bind_flags, 0, flag_size);
        memset(unbind_flags, 0, flag_size);
        m_bind_monitor.Lock();
        for (unsigned int i = 0; i < m_bind_num; ++i) {
            const unsigned int index = i / 8;
            const unsigned char bit = 1 << (i % 8);
            if (m_binds[i].bind_request) {
                bind_flags[index] |= bit;
                changed = 1;
            }
            if (m_binds[i].unbind_request) {
                unbind_flags[index] |= bit;
                changed = 1;
            }
        }
        m_bind_monitor.Unlock();

        if (!changed) {
            for (unsigned int i = 0; i < m_reader_num; ++i) {
                Reader* reader = &m_readers[i];
                if (reader->request) continue;
                FileRequest* request = sub_1402de090(&m_requests);
                if (!request || sub_1402de350(request)) break;
                CriFsFileInfo info;
                int found;
                if (sub_140a0e964(m_binder, request->GetPathBuffer(), &info, &found) == 0 && found) {
                    reader->size = info.size;
                    const char* path = request->GetPath();
                    reader->buffer = HeapAlloc(nullptr, -1, path, reader->size, 16);
                    if (!reader->buffer) {
                        reader->size = 0;
                        break;
                    }
                    reader->stopped = 0;
                    reader->request = request;
                    sub_1402ddd90(&m_requests, request);
                    m_requests.ReconcileRequests(reader->request);
                    const long long size = reader->size;
                    sub_140a13310(reader->loader, m_binder, reader->request->GetPathBuffer(), 0, size, reader->buffer,
                                  size);
                } else {
                    sub_1402ddd90(&m_requests, request);
                    m_requests.ReconcileRequests(request);
                    sub_1402de630(request);
                    sub_1402ddb20(&m_requests, request);
                }
            }
        } else if (!loading) {
            // Archives change only while no file is read.
            for (unsigned int i = 0; i < m_bind_num; ++i) {
                BindEntry* entry = &m_binds[i];
                const unsigned int index = i / 8;
                const unsigned char bit = 1 << (i % 8);
                if (unbind_flags[index] & bit) {
                    if (entry->bind.IsIdle()) {
                        m_bind_monitor.Lock();
                        entry->bind_request = 0;
                        entry->unbind_request = 0;
                        m_bind_monitor.Unlock();
                    } else if (entry->bind.IsCompleted()) {
                        entry->bind.Clear();
                    }
                } else if (bind_flags[index] & bit) {
                    if (entry->bind.IsCompleted()) {
                        m_bind_monitor.Lock();
                        entry->bind_request = 0;
                        entry->unbind_request = 0;
                        m_bind_monitor.Unlock();
                    } else if (entry->bind.IsFailed()) {
                        m_bind_monitor.Lock();
                        entry->bind_request = 0;
                        entry->unbind_request = 0;
                        m_bind_monitor.Unlock();
                        char text[0x400];
                        sprintf_s(text, BROKEN_FILE_TEXT, entry->bind.GetPath());
                        MessageBoxA(nullptr, text, "Error", MB_ICONERROR);
                        exit(1);
                    } else if (!entry->bind.IsBinding()) {
                        entry->bind.Start();
                    }
                }
            }
        }
        m_requests.RecycleIdleRequests();
        m_worker_monitor.Unlock();
        Sleep(10);
    }

    for (unsigned int i = 0; i < m_reader_num; ++i) {
        Reader* reader = &m_readers[i];
        if (reader->request && !reader->stopped) {
            sub_140a13578(reader->loader);
            reader->stopped = 1;
        }
    }
    for (;;) {
        int loading = 0;
        for (unsigned int i = 0; i < m_reader_num; ++i) {
            Reader* reader = &m_readers[i];
            if (!reader->request) continue;
            int status;
            sub_140a1320c(reader->loader, &status);
            if (status != kLoaderLoading) {
                sub_1402de630(reader->request);
                reader->size = 0;
                HeapFree(reader->buffer);
                reader->buffer = nullptr;
                sub_1402ddb20(&m_requests, reader->request);
                reader->request = nullptr;
            } else {
                loading = 1;
            }
        }
        if (!loading) break;
        Sleep(10);
    }
    m_requests.ConsolidateRequests();
    sub_1402de570(&m_requests);
    ReleaseList(*sub_1402de050(&m_requests));
    sub_1402de580(&m_requests);

    int bound;
    do {
        bound = 0;
        for (unsigned int i = 0; i < m_bind_num; ++i) {
            BindEntry* entry = &m_binds[i];
            if (entry->bind.IsBinding()) {
                bound = 1;
            } else if (entry->bind.IsCompleted()) {
                entry->bind.Clear();
                bound = 1;
            }
        }
    } while (bound);
    if (bind_flags) delete[] bind_flags;
    if (unbind_flags) delete[] unbind_flags;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
