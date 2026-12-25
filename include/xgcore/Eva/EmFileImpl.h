#pragma once
#include "Eva/EmHandlePool.h"
#include "Eva/EmZipImpl.h"
#include "Eva/IEmFile.h"
#include "Eva/IEmFileSystem.h"

// The file objects behind IEmFile and the file system that hands them out.
// GUESS: every name in this file.
namespace XG {
namespace Eva {

// Writes the text in lower case to out. sub_1800280d0
char* ToLowerCase(char* first, char* last, char* out);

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

private:
    void Process() {
        if (m_handle && !m_handle->IsError()) {
            const unsigned int access = m_flags & ACCESS_MASK;
            if (access == ACCESS_READ) Read(nullptr);
            else if (access == ACCESS_WRITE) Write(nullptr);
        }
    }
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

    EmPooledFile* m_file;            // 0x008
    char m_name[0x100];              // 0x010
    unsigned int m_flags;            // 0x110
    void* m_buffer;                  // 0x118
    __int64 m_size;                  // 0x120
    int m_unk128;                    // 0x128
    EmFileRequest* m_previous;       // 0x130
    EmFileRequest* m_next;           // 0x138
    EmFileCallbackBase* m_callback;  // 0x140 owned
    EmCriticalSection m_lock;        // 0x148
};
static_assert(sizeof(EmFileRequest) == 0x170, "EmFileRequest size");

class EmFileSystemImpl : public IEmFileSystem {
public:
    enum { ERROR_DEVICE = -104 };

    static EmFileSystemImpl* GetInstance();  // sub_1800268e0

    int Release(EmFileRequest* request);  // sub_180027340
    void SetLastError(int error) { m_last_error = error; }

    unsigned char m_unk08[0x9c];
    int m_last_error;  // 0xa4
};

}  // namespace Eva
}  // namespace XG
