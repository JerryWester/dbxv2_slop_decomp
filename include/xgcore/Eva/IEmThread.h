#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmThread {
public:
    IEmThread();
    // vtable (??_7IEmThread): Uninstantiate, deleting dtor, then seven pure
    // slots implemented by the Windows thread class (#551).
    virtual void Uninstantiate();
    virtual ~IEmThread();
    virtual void vf10() = 0;
    virtual void vf18() = 0;
    virtual void vf20() = 0;
    virtual void vf28() = 0;
    virtual void vf30() = 0;
    virtual void vf38() = 0;
    virtual void vf40() = 0;

    static IEmThread* Instantiate(const char* name, int line, const char* file, void* allocator);

    static void Sleep(unsigned int ms);
    static unsigned int AtomicAdd(unsigned int* p, unsigned int value);
    static unsigned int AtomicIncrement(unsigned int* p);
    static unsigned int AtomicDecrement(unsigned int* p);
    static unsigned int AtomicExchange(unsigned int* p, unsigned int value);
    static unsigned int AtomicCompareExchange(unsigned int* p, unsigned int value, unsigned int comparand);
    static void* AtomicExchangePointer(void** p, void* value);
    static void* AtomicCompareExchangePointer(void** p, void* value, void* comparand);
};

}  // namespace Eva
}  // namespace XG
