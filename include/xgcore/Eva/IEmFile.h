#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmFileHandle {
public:
    enum Mode {
        kMode_Read = 0,
        kMode_Write = 1,
    };

    IEmFileHandle();
    virtual ~IEmFileHandle();
    // GUESS: every name below. Read and Write take the wanted size and give back
    // the real one.
    virtual void Close() = 0;                                      // [1] +0x08
    virtual int Read(void* buffer, unsigned int* size) = 0;        // [2] +0x10
    virtual int Write(const void* data, unsigned int* size) = 0;   // [3] +0x18
    virtual int Seek(__int64 position) = 0;                        // [4] +0x20
    virtual __int64 GetSize() const = 0;                           // [5] +0x28
    virtual __int64 GetTime() const = 0;                           // [6] +0x30
    virtual int IsError() const = 0;                               // [7] +0x38
    virtual int GetError() const = 0;                              // [8] +0x40

    enum Error {
        ERROR_FAILED = -1,
        ERROR_NOT_THERE = -103,  // the drive is not ready or the file has gone
    };

    static IEmFileHandle* Open(const char* path, Mode mode, unsigned int flags, char* out_path);
};

class XGCORE_API IEmFile {
public:
    IEmFile();
    virtual void Uninstantiate();      // [0] +0x00
    // GUESS: the names of the slots 1 to 7.
    virtual int Load(const char* name, unsigned int flags, void* buffer, __int64 size) = 0;  // [1] +0x08
    virtual int Close() = 0;                                                                 // [2] +0x10
    virtual int Save(const char* name, const void* data, __int64 size) = 0;                  // [3] +0x18
    virtual void* GetData() = 0;                                                             // [5] +0x28
    virtual const void* GetData() const = 0;                                                 // [4] +0x20
    virtual __int64 GetSize() const = 0;                                                     // [6] +0x30
    virtual const char* GetName() const = 0;                                                 // [7] +0x38
    virtual int GetStatus() const = 0; // [8] +0x40
    virtual int GetError() const = 0;  // [9] +0x48
    virtual ~IEmFile();                // [10] +0x50

    static IEmFile* Instantiate(const char* file, int line, const char* name, void* arg);
    static int TryOpen(const char* path, unsigned int flags);
    static int SearchFile(const char* path, char* out_path, unsigned int flags);

    int IsError() const;
    int IsComplete() const;
};

}  // namespace Eva
}  // namespace XG
