#include <windows.h>
#include "Eva/IEmThread.h"

namespace XG {
namespace Eva {

IEmThread::IEmThread() {}
IEmThread::~IEmThread() {}

void IEmThread::Sleep(unsigned int ms) { ::Sleep(ms); }

// Each returns the value before the operation, except Increment and
// Decrement, which return the new value.
unsigned int IEmThread::AtomicAdd(unsigned int* p, unsigned int value) {
    return _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(p), value);
}
unsigned int IEmThread::AtomicIncrement(unsigned int* p) {
    return _InterlockedIncrement(reinterpret_cast<volatile long*>(p));
}
unsigned int IEmThread::AtomicDecrement(unsigned int* p) {
    return _InterlockedDecrement(reinterpret_cast<volatile long*>(p));
}
unsigned int IEmThread::AtomicExchange(unsigned int* p, unsigned int value) {
    return _InterlockedExchange(reinterpret_cast<volatile long*>(p), value);
}
unsigned int IEmThread::AtomicCompareExchange(unsigned int* p, unsigned int value, unsigned int comparand) {
    return _InterlockedCompareExchange(reinterpret_cast<volatile long*>(p), value, comparand);
}
void* IEmThread::AtomicExchangePointer(void** p, void* value) {
    return _InterlockedExchangePointer(p, value);
}
void* IEmThread::AtomicCompareExchangePointer(void** p, void* value, void* comparand) {
    return _InterlockedCompareExchangePointer(p, value, comparand);
}

}  // namespace Eva
}  // namespace XG
