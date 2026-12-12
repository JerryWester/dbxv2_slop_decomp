#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

// Bounded callback/setup ABI observed in the Windows implementation.
// Names are descriptive; the original application class interfaces are unknown.
struct EmThreadData {
    void* data;
    int stop_requested;
    unsigned int exit_code;
};
class EmThreadTask {
public:
    virtual int Run(EmThreadData* data) = 0;
    virtual ~EmThreadTask();  // declaration only; implementation belongs to the task
};
struct EmThreadSetup {
    unsigned int flags;
    unsigned char reserved04[4];
    unsigned int stack_size;
    unsigned char reserved0c[4];
    EmThreadTask* task;
    void* data;
    int priority;
    unsigned char reserved24[4];
    const char* name;
};

class XGCORE_API IEmThread {
public:
    IEmThread();
    // vtable (??_7IEmThread): Uninstantiate, deleting dtor, then seven pure
    // slots implemented by the Windows thread class (#551).
    virtual void Uninstantiate();
    virtual ~IEmThread();
    virtual int vf10(const EmThreadSetup* setup) = 0;  // start
    virtual void vf18() = 0;  // stop/join and release
    virtual int vf20() const = 0;  // state is0 or2
    virtual int vf28() const = 0;  // state
    virtual unsigned int vf30() const = 0;  // exit code
    virtual void vf38() = 0;  // wake optional event
    virtual void vf40() = 0;  // request stop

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
