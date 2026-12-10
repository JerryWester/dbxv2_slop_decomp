#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmZip {
public:
    IEmZip();
    virtual void Uninstantiate();   // [0] +0x00
    virtual ~IEmZip();              // [1] +0x08
    virtual void vf10() = 0;        // [2] +0x10
    virtual void vf18() = 0;        // [3] +0x18
    virtual int GetStatus() const = 0;  // [4] +0x20
    virtual void vf28() = 0;        // [5] +0x28
    virtual void vf30() = 0;        // [6] +0x30
    virtual void vf38() = 0;        // [7] +0x38
    virtual void vf40() = 0;        // [8] +0x40
    virtual void vf48() = 0;        // [9] +0x48
    virtual void vf50() = 0;        // [10] +0x50

    int IsComplete() const;
    int IsError() const;

    static IEmZip* Instantiate(const char* name, int line, const char* file, void* allocator);
};

}  // namespace Eva
}  // namespace XG
