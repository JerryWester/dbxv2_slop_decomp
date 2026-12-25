#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmZip {
public:
    IEmZip();
    virtual void Uninstantiate();   // [0] +0x00
    virtual ~IEmZip();              // [1] +0x08
    // GUESS: the names of the slots, except GetStatus. 0 or -1.
    virtual int Compress(const void* data, int size, unsigned int flags) = 0;    // [2] +0x10
    virtual int Decompress(const void* data, int size, unsigned int flags) = 0;  // [3] +0x18
    virtual int GetStatus() const = 0;         // [4] +0x20
    virtual const void* GetOutput() const = 0;  // [5], [6] the same function
    virtual void* GetOutput() = 0;
    virtual int GetOutputSize() const = 0;     // [7] +0x38
    virtual int GetMode() const = 0;           // [8] +0x40
    virtual int GetSize() const = 0;           // [9] +0x48
    virtual int GetProcessedSize() const = 0;  // [10] +0x50

    int IsComplete() const;
    int IsError() const;

    static IEmZip* Instantiate(const char* name, int line, const char* file, void* allocator);
};

}  // namespace Eva
}  // namespace XG
