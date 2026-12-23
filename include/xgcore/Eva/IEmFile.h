#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmFileHandle {
public:
    enum Mode {
        kMode_Read = 0,
    };

    IEmFileHandle();
    virtual ~IEmFileHandle();
    virtual void Close() = 0;       // [1] +0x08
    // GUESS: name. size is the wanted size, and the read one afterwards.
    virtual void Read(void* buffer, unsigned int* size) = 0;  // [2] +0x10
    virtual void vf18() = 0;        // [3] +0x18
    virtual void vf20() = 0;        // [4] +0x20
    virtual void vf28() = 0;        // [5] +0x28
    virtual void vf30() = 0;        // [6] +0x30
    virtual int GetError() const = 0;  // [7] +0x38

    static IEmFileHandle* Open(const char* path, Mode mode, unsigned int flags, char* out_path);
};

class XGCORE_API IEmFile {
public:
    IEmFile();
    virtual void Uninstantiate();      // [0] +0x00
    virtual void vf08() = 0;           // [1] +0x08
    virtual void vf10() = 0;           // [2] +0x10
    virtual void vf18() = 0;           // [3] +0x18
    virtual void vf20() = 0;           // [4] +0x20
    virtual void vf28() = 0;           // [5] +0x28
    virtual int vf30() = 0;            // [6] +0x30
    virtual const char* vf38() = 0;    // [7] +0x38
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
