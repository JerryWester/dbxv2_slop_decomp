#include <windows.h>
#include "Eva/IEmThread.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

namespace {
// Windows thread implementation (vtable dat_180352fd8, 0x48 bytes); its
// methods (0x1800bb310..0x1800bb560) are not yet decompiled.
class EmThreadImpl : public IEmThread {
public:
    EmThreadImpl()
        : m_unk08(0), m_unk10(0), m_unk18(0), m_unk20(0), m_unk28(0), m_unk30(0), m_unk38(0), m_unk40(0) {}
    virtual void vf10() override {}
    virtual void vf18() override {}
    virtual void vf20() override {}
    virtual void vf28() override {}
    virtual void vf30() override {}
    virtual void vf38() override {}
    virtual void vf40() override {}

    unsigned __int64 m_unk08;
    unsigned __int64 m_unk10;
    unsigned int m_unk18;
    unsigned __int64 m_unk20;
    unsigned __int64 m_unk28;
    unsigned __int64 m_unk30;
    unsigned __int64 m_unk38;
    unsigned __int64 m_unk40;
};
}  // namespace

IEmThread::IEmThread() {}
IEmThread::~IEmThread() {}

// Folded with IEmZip::Uninstantiate (0x18000feb0) in retail.
void IEmThread::Uninstantiate() {
    delete this;
}

// NON_MATCHING: retail LTCG omits the unused g_heap receiver load in rcx (#267).
IEmThread* IEmThread::Instantiate(const char* name, int line, const char* file, void* allocator) {
    (void)allocator;
    return new (name, line, file) EmThreadImpl();
}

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
