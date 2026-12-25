#pragma once
#include "Eva/EmCriticalSection.h"
#include "Eva/IEmFile.h"
#include "Eva/IEmFileSystem.h"
#include "Eva/EmSyncPoint.h"
#include "Eva/IEmThread.h"

// The file objects behind IEmFile and the file system that hands them out.
// GUESS: every name in this file.
namespace XG {
namespace Eva {

class EmFileArchiveList;
struct EmZipStream;

// Copies the text to out with every slash as a backslash.
char* ToBackslashes(char* first, char* last, char* out);

// One file that is read into memory or written from it, a block at a time.
class EmFile : public IEmFile {
public:
    enum Status {
        STATUS_NONE = 0,
        STATUS_OPENED = 2,
        STATUS_READY = 3,
        STATUS_RUNNING = 4,
        STATUS_DONE = 6,
        STATUS_FAILED = -1,
    };
    enum Error {
        ERROR_BAD_ACCESS = -3,
        ERROR_NO_BUFFER = -5,
        ERROR_NOT_OPENED = -7,
    };
    enum Flags {
        FLAG_SHARED = 1,            // two requests for one name get the same file
        FLAG_QUIET = 0x800,         // Load and Save do not report an error
        FLAG_UNPACK = 0x4000,       // unpacks a file that starts with "#EMZ"
        FLAG_KNOWN_SIZE = 0x10000,  // opened before, so the size is known
        ACCESS_READ = 0,
        ACCESS_WRITE = 0x40000000,
        ACCESS_MASK = 0xc0000000,
    };

    EmFile();
    ~EmFile() override { EmFile::Close(); }

    int Load(const char* name, unsigned int flags, void* buffer, __int64 size) override;
    int Close() override;  // sub_1800204d0
    int Save(const char* name, const void* data, __int64 size) override;
    void* GetData() override { return m_status == STATUS_DONE ? m_buffer : nullptr; }
    const void* GetData() const override { return m_status == STATUS_DONE ? m_buffer : nullptr; }
    __int64 GetSize() const override;
    const char* GetName() const override { return m_name; }
    int GetStatus() const override { return m_status; }
    int GetError() const override;
    virtual int Open(const char* name, unsigned int flags);  // [11]
    virtual int CloseHandle();                               // [12]
    virtual void Reset();                                    // [13]

    void SetName(const char* name);
    // Take the size of the next block and give back how much was done. A null
    // pointer does everything that is left.
    int Read(unsigned int* size);
    int Write(unsigned int* size);

    void GetInfo(EmFileInfo& info);
    void AllocateBuffer();          // sub_180020780
    int Unpack(unsigned int* size);  // sub_180020ad0
    int OpenPacked();               // sub_180020d30

    char m_name[0x100];       // 0x008
    IEmFileHandle* m_handle;  // 0x108
    int m_status;             // 0x110
    int m_error;              // 0x114
    unsigned char* m_buffer;  // 0x118
    unsigned int m_flags;     // 0x120
    __int64 m_size;           // 0x128
    __int64 m_processed;      // 0x130
    EmZipStream* m_stream;    // 0x138 of a packed file
    void* m_user_buffer;      // 0x140
    __int64 m_user_size;      // 0x148

    void ProcessAll() {
        if (m_handle && !m_handle->IsError()) {
            const unsigned int access = m_flags & ACCESS_MASK;
            if (access == ACCESS_READ) Read(nullptr);
            else if (access == ACCESS_WRITE) Write(nullptr);
        }
    }
    // Reads or writes at most so many bytes and gives how many it was.
    unsigned int Process(unsigned int size) {
        if (!m_handle || m_handle->IsError()) return 0;
        const unsigned int access = m_flags & ACCESS_MASK;
        if (access == ACCESS_READ) Read(&size);
        else if (access == ACCESS_WRITE) Write(&size);
        return size;
    }

private:
    void ReportError();
};
static_assert(sizeof(EmFile) == 0x150, "EmFile size");

// A file in the pool of the file system, with one owner for each request.
class EmPooledFile : public EmFile {
public:
    EmPooledFile();
    ~EmPooledFile() override;

    int Load(const char*, unsigned int, void*, __int64) override { return 0; }
    int Close() override;
    int Save(const char*, const void*, __int64) override { return 0; }
    int Open(const char* name, unsigned int flags) override;
    void Reset() override;

    int m_owners;  // 0x150
};
static_assert(sizeof(EmPooledFile) == 0x158, "EmPooledFile size");

// What a caller of the file system gets: the wish to have a file, and the file
// as soon as the thread has opened it.
class EmFileRequest : public IEmFile {
public:
    // The place in the queue.
    enum Priority {
        PRIORITY_LOW = 0,
        PRIORITY_NORMAL = 8,
        PRIORITY_FIRST = 0x10,
        PRIORITY_LAST = 0x18,
        PRIORITY_MASK = 0x18,
    };

    EmFileRequest();
    ~EmFileRequest() override;

    void Uninstantiate() override { Close(); }
    int Load(const char*, unsigned int, void*, __int64) override { return 0; }
    int Close() override;
    int Save(const char*, const void*, __int64) override { return 0; }
    void* GetData() override { return m_file ? m_file->GetData() : nullptr; }
    const void* GetData() const override { return m_file ? m_file->GetData() : nullptr; }
    __int64 GetSize() const override { return m_file ? m_file->GetSize() : -1; }
    const char* GetName() const override { return m_name; }
    int GetStatus() const override;
    int GetError() const override;

    void Reset();
    void SetName(const char* name);
    // Takes over the callback. sub_180026140
    void SetCallback(EmFileCallbackBase* callback);
    void GetInfo(EmEntryInfo& info);

    EmPooledFile* m_file;            // 0x008
    char m_name[0x100];              // 0x010
    unsigned int m_flags;            // 0x110
    void* m_buffer;                  // 0x118
    __int64 m_size;                  // 0x120
    int m_used;                      // 0x128
    EmFileRequest* m_previous;       // 0x130
    EmFileRequest* m_next;           // 0x138
    EmFileCallbackBase* m_callback;  // 0x140 owned
    EmCriticalSection m_lock;        // 0x148
};
static_assert(sizeof(EmFileRequest) == 0x170, "EmFileRequest size");

// What the thread shall do with a request.
struct EmFileOrder {
    enum Type { ORDER_LOAD = 0, ORDER_SAVE = 1, ORDER_RELEASE = 2 };

    int m_type;                // 0x00
    EmFileRequest* m_request;  // 0x08
    EmFileOrder* m_previous;   // 0x10
    EmFileOrder* m_next;       // 0x18
};

// Calls a method of an object as the work of a thread.
template <class T>
class EmThreadMethodTask : public EmThreadTask {
public:
    EmThreadMethodTask(T* object, int (T::*method)(EmThreadData* data)) : m_object(object), m_method(method) {}
    int Run(EmThreadData* data) override {
        if (m_object && m_method) return (m_object->*m_method)(data);
        return 1;
    }

    T* m_object;                             // 0x08
    int (T::*m_method)(EmThreadData* data);  // 0x10
};

// Hands out requests from a pool and works on them in a thread. Orders go to the
// thread through a list, so that the caller does not wait while a file is read.
class EmFileSystemImpl : public IEmFileSystem {
public:
    enum { ERROR_DEVICE = -104 };

    static EmFileSystemImpl* GetInstance();
    static void SetDefaultPath(const char* path);
    void Initialize(const EmFileSystemCaps* caps);  // sub_180026950
    void Finalize();                                // sub_180027000

    EmFileSystemImpl();
    ~EmFileSystemImpl() override;

    void Wake() override { m_event.Notify(); }
    void SetPaused(int paused) override { m_paused = paused; }
    int IsPaused() const override { return m_paused; }
    int IsRunning() const override { return m_running; }
    IEmFile* LoadFile(const char* name, unsigned int flags, void* buffer, __int64 size,
                      EmFileCallbackBase* callback) override;
    IEmFile* SaveFile(const char* name, const void* data, __int64 size, unsigned int flags) override;
    int CloseFile(IEmFile* file) override { return file->Close(); }
    void Lock() override { m_active_lock.Enter(); }
    void Unlock() override { m_active_lock.Leave(); }
    int GetOpenFileCount() const override { return m_open_files; }
    int GetMaxFileCount() const override { return m_max_files; }
    int GetRequestCount() const override { return m_used_requests; }
    int GetMaxRequestCount() const override { return m_max_requests; }
    int GetOrderCount() const override { return m_used_orders; }
    int GetMaxOrderCount() const override { return m_max_orders; }
    void vf16(EmFileSystemUnknown16& value) override {
        value.m_unk00 = 0;
        value.m_unk04 = 0;
    }
    int vf17() const override { return m_running; }
    int vf18() const override { return m_unk88; }
    void FindFiles(const char* directory, std::vector<EmFoundFile>& files) override;
    int HasError() const override { return m_last_error != 0; }
    int GetLastError() const override { return m_last_error; }
    void ClearError() override { m_last_error = 0; }
    void AddArchive(const char* path, const char* directory) override;
    void RemoveArchive(const char* path) override;
    void UpdateProgress() override;
    __int64 GetProcessedSize() const override { return m_processed_size; }
    __int64 GetTotalSize() const override { return m_total_size; }

    void SetLastError(int error) { m_last_error = error; }
    int Release(EmFileRequest* request);
    void GetEntryInfo(int index, EmEntryInfo& info);
    void GetFileInfo(int index, EmFileInfo& info);

    // The pools.
    EmFileRequest* TakeRequest();
    void ReturnRequest(EmFileRequest* request);
    EmFileOrder* TakeOrder();
    void PushOrder(EmFileOrder* order);
    EmPooledFile* FindSharedFile(EmFileRequest* request);

    // The work of the thread.
    int Process(EmThreadData* data);
    void ExecuteOrders(EmFileOrder* order);
    void InsertRequest(EmFileRequest* request);
    void RemoveRequest(EmFileRequest* request);
    void OpenFile(EmFileRequest* request);

    EmPooledFile* m_files;            // 0x008
    EmPooledFile** m_free_files;      // 0x010
    EmFileRequest* m_requests;        // 0x018
    EmFileRequest** m_free_requests;  // 0x020 a ring
    EmFileOrder* m_orders;            // 0x028
    EmFileOrder** m_free_orders;      // 0x030
    int m_open_files;                 // 0x038
    int m_max_files;                  // 0x03c
    int m_used_requests;              // 0x040
    int m_next_free_request;          // 0x044
    int m_last_free_request;          // 0x048
    int m_max_requests;               // 0x04c
    int m_used_orders;                // 0x050
    int m_max_orders;                 // 0x054
    EmFileRequest* m_first_request;   // 0x058
    EmFileRequest* m_last_request;    // 0x060
    EmFileOrder* m_first_order;       // 0x068
    EmFileOrder* m_last_order;        // 0x070
    int m_running;                    // 0x078
    int m_unk7c;                      // 0x07c
    int m_paused;                     // 0x080
    int m_unk84;                      // 0x084
    int m_unk88;                      // 0x088
    unsigned int m_step_size;         // 0x08c bytes for one step of the thread
    __int64 m_total_size;             // 0x090
    __int64 m_processed_size;         // 0x098
    int m_unka0;                      // 0x0a0
    int m_last_error;                 // 0x0a4
    EmFileArchiveList* m_archives;    // 0x0a8
    IEmThread* m_thread;              // 0x0b0
    EmSyncPoint m_event;              // 0x0b8
    EmCriticalSection m_file_lock;    // 0x0c0
    EmCriticalSection m_request_lock; // 0x0e8
    EmCriticalSection m_order_lock;   // 0x110 of the pool
    EmCriticalSection m_active_lock;  // 0x138 of the requests in work
    EmCriticalSection m_queue_lock;   // 0x160 of the orders in the list

private:
    void ReturnFile(EmPooledFile* file) {
        EmScopedLock lock(m_file_lock);
        m_free_files[--m_open_files] = file;
    }
    void ReturnOrder(EmFileOrder* order) {
        EmScopedLock lock(m_order_lock);
        if (m_used_orders > 0) m_free_orders[--m_used_orders] = order;
    }
};
static_assert(sizeof(EmFileSystemImpl) == 0x188, "EmFileSystemImpl size");

}  // namespace Eva
}  // namespace XG
