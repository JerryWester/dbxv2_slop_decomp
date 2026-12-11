#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmThread {
public:
    IEmThread();
    virtual ~IEmThread();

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
