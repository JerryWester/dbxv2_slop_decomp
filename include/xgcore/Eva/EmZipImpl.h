#pragma once
#include <windows.h>

#include "Eva/EmHandlePool.h"
#include "Eva/IEmZip.h"
#include "Eva/IEmZipSystem.h"

namespace XG {
namespace Eva {

// The stream of zlib (public interface, built with a 32-bit uLong).
struct EmZipStream {
    const unsigned char* next_in;                                     // 0x00
    unsigned int avail_in;                                            // 0x08
    unsigned int total_in;                                            // 0x0c
    unsigned char* next_out;                                          // 0x10
    unsigned int avail_out;                                           // 0x18
    unsigned int total_out;                                           // 0x1c
    const char* msg;                                                  // 0x20
    void* state;                                                      // 0x28
    void* (*zalloc)(void* opaque, unsigned int items, unsigned int size);  // 0x30
    void (*zfree)(void* opaque, void* address);                       // 0x38
    void* opaque;                                                     // 0x40
    int data_type;                                                    // 0x48
    unsigned int adler;                                               // 0x4c
    unsigned int reserved;                                            // 0x50
};

// In front of the data that is not packed as a gzip file.
struct EMZ_HEADER {
    char magic[4];         // 0x00 "#EMZ"
    unsigned int crc;      // 0x04
    int size;              // 0x08 unpacked
    unsigned char offset;  // 0x0c of the packed data
};

// Packs or unpacks one block of data. The names of all members are guesses.
class EmZipImpl : public IEmZip {
public:
    enum Status {
        STATUS_NONE = 0,
        STATUS_READY = 1,
        STATUS_RUNNING = 2,
        STATUS_DONE = 3,
        ERROR_FAILED = -1,
        ERROR_BAD_DATA = -4,
        ERROR_MEMORY = -6,
        ERROR_BUFFER = 0x81000000,
    };
    enum Mode { MODE_COMPRESS = 1, MODE_DECOMPRESS = 2 };
    enum { FLAG_EMZ = 0x20 };

    EmZipImpl() : m_status(0), m_mode(0), m_input(nullptr), m_output(nullptr), m_size(0), m_processed(0),
                  m_expected_size(0), m_output_size(0), m_expected_crc(0), m_crc(0), m_flags(0) {
        memset(&m_stream, 0, sizeof(m_stream));
    }
    virtual ~EmZipImpl();  // sub_18009e870

    virtual int Compress(const void* data, int size, unsigned int flags) override;
    virtual int Decompress(const void* data, int size, unsigned int flags) override;
    virtual int GetStatus() const override { return m_status; }
    virtual void* GetOutput() override { return m_output; }
    virtual const void* GetOutput() const override { return m_output; }
    virtual int GetOutputSize() const override { return m_output_size; }
    virtual int GetMode() const override { return m_mode; }
    virtual int GetSize() const override { return m_size; }
    virtual int GetProcessedSize() const override { return m_processed; }
    // Works on at most so many bytes of the input and returns how many it took.
    virtual int Process(int size);

    void BeginCompress(const void* data, int size, unsigned int flags);  // sub_18009ec90
    void BeginDecompress(const void* data, int size, unsigned int flags);
    int ProcessCompress(int size);
    int ProcessDecompress(int size);
    void SetError(int error);
    void AllocateOutput();  // sub_18009f0d0

    int m_status;                  // 0x08
    int m_mode;                    // 0x0c
    const unsigned char* m_input;  // 0x10
    unsigned char* m_output;       // 0x18
    int m_size;                    // 0x20
    int m_processed;               // 0x24
    int m_expected_size;           // 0x28
    int m_output_size;             // 0x2c
    EmZipStream m_stream;          // 0x30
    unsigned int m_expected_crc;   // 0x88
    unsigned int m_crc;            // 0x8c
    unsigned int m_flags;          // 0x90
};

// A block that waits in the queue of the system instead of being worked on at once.
class EmZipJob : public EmZipImpl {
public:
    virtual void Uninstantiate() override { IEmZipSystem::ReleaseJob(this); }
    virtual int Compress(const void* data, int size, unsigned int flags) override;
    virtual int Decompress(const void* data, int size, unsigned int flags) override;

    EmZipJob* m_prev;  // 0x98
    EmZipJob* m_next;  // 0xa0
};

struct EmZipJobList {
    EmZipJobList() : m_first(nullptr), m_last(nullptr) {}
    void PushBack(EmZipJob* job) {
        if (m_last) m_last->m_next = job;
        else m_first = job;
        job->m_prev = m_last;
        job->m_next = nullptr;
        m_last = job;
    }
    void Remove(EmZipJob* job) {
        if (job->m_prev) job->m_prev->m_next = job->m_next;
        else m_first = job->m_next;
        if (job->m_next) job->m_next->m_prev = job->m_prev;
        else m_last = job->m_prev;
        job->m_next = nullptr;
        job->m_prev = nullptr;
    }
    EmZipJob* Find(const IEmZip* job) const {
        EmZipJob* it = m_first;
        while (it && it != job) it = it->m_next;
        return it;
    }

    EmZipJob* m_first;  // 0x00
    EmZipJob* m_last;   // 0x08
};

// The names of all members are guesses.
class EmZipSystemImpl : public IEmZipSystem {
public:
    EmZipSystemImpl() : m_process_size(0), m_progress_size(0), m_waiting_lock(0), m_active_lock(0) {}

    static EmZipSystemImpl* GetInstance();
    static IEmZip* CreateJob();  // sub_18009f110

    void Enqueue(EmZipJob* job);
    void ReleaseJob(IEmZip* job);
    void Execute();
    void RemoveWaiting(EmZipJob* job);
    void RemoveActive(EmZipJob* job);

    EmZipJobList m_active;             // 0x08
    EmZipJobList m_waiting;            // 0x18
    int m_process_size;                // 0x28
    int m_progress_size;               // 0x2c
    EmCriticalSection m_waiting_lock;  // 0x30
    EmCriticalSection m_active_lock;   // 0x58
};

}  // namespace Eva
}  // namespace XG
