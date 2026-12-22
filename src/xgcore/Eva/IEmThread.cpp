#include <windows.h>
#include "Eva/IEmThread.h"
#include "Eva/EmSyncPoint.h"
#include <process.h>
#include <cstddef>
#include <cstdint>
#include "XG/Heap.h"

namespace XG {
namespace Eva {

// Named rather than anonymous: the hash of an anonymous namespace depends on
// the build path, so its symbols cannot be listed.
// Windows thread implementation, vtable0x180352fd8, extent0x48.
class EmThreadImpl : public IEmThread {
public:
    EmThreadImpl()
        : m_handle(nullptr), m_threadId(0), m_status(0), m_flags(0),
          m_event(nullptr), m_task(nullptr), m_control{nullptr, 0, 0}, m_unknown40(0) {}
    ~EmThreadImpl();
    int vf10(const EmThreadSetup* setup) override;
    void vf18() override;
    int vf20() const override { return (m_status & ~2) == 0; }
    int vf28() const override { return m_status; }
    unsigned int vf30() const override { return m_control.exit_code; }
    void vf38() override;
    void vf40() override { m_control.stop_requested = 1; }
    static unsigned int __stdcall Entry(void* instance);

    void* m_handle;                 //0x08
    unsigned int m_threadId;        //0x10
    int m_status;                   //0x14:0 idle,1 running,2 finished,3 waiting,4 stopping
    unsigned int m_flags;           //0x18, bit0 enables the event gate
    EmSyncPoint* m_event;           //0x20, owned
    EmThreadTask* m_task;           //0x28, owned after successful start
    EmThreadData m_control;         //0x30, data/stop request/exit code
    std::uint64_t m_unknown40;      //0x40, cleared at start, remaining role unknown
};
static_assert(sizeof(EmThreadImpl) == 0x48, "thread implementation extent");
static_assert(offsetof(EmThreadImpl, m_status) == 0x14, "thread state");
static_assert(offsetof(EmThreadImpl, m_control) == 0x30, "worker control block");
static_assert(offsetof(EmThreadSetup, task) == 0x10, "setup task");
static_assert(offsetof(EmThreadSetup, name) == 0x28, "setup debugger name");

void SetThreadDebugName(unsigned int id, const char* name) {
    if (name) {
        struct NameInfo { DWORD kind; const char* name; DWORD id; DWORD flags; };
        NameInfo info = {0x1000, name, id, 0};
        __try {
            RaiseException(0x406d1388, 0, sizeof(info) / sizeof(ULONG_PTR),
                           reinterpret_cast<const ULONG_PTR*>(&info));
        } __except (EXCEPTION_CONTINUE_EXECUTION) {
        }
    }
}

EmThreadImpl::~EmThreadImpl() { vf18(); }

int EmThreadImpl::vf10(const EmThreadSetup* setup) {
    if (!setup) return 0;
    vf18();
    if (!setup->task) return 0;
    m_control.data = nullptr;
    m_control.stop_requested = 0;
    m_control.exit_code = 0;
    m_unknown40 = 0;
    m_status = 0;
    m_handle = reinterpret_cast<void*>(_beginthreadex(nullptr, setup->stack_size,
                               Entry, this, CREATE_SUSPENDED, &m_threadId));
    if (!m_handle || m_handle == INVALID_HANDLE_VALUE) return 0;
    SetThreadDebugName(m_threadId, setup->name);
    SetThreadPriority(m_handle, setup->priority);
    m_task = setup->task;
    m_control.data = setup->data;
    m_flags = setup->flags;
    if (m_flags & 1) m_event = new (nullptr, -1, nullptr) EmSyncPoint();
    m_status = 1;
    ResumeThread(m_handle);
    return 1;
}

void EmThreadImpl::vf18() {
    if (m_status) {
        vf40();
        while (m_status != 2) {
            vf38();
            ::Sleep(0);
        }
        if (m_handle && m_handle != INVALID_HANDLE_VALUE) {
            CloseHandle(m_handle);
            m_handle = nullptr;
        }
        if (m_event) {
            delete m_event;
            m_event = nullptr;
        }
        if (m_task) {
            delete m_task;
            m_task = nullptr;
        }
    }
}

void EmThreadImpl::vf38() { if (m_event) m_event->Notify(); }

unsigned int __stdcall EmThreadImpl::Entry(void* instance) {
    EmThreadImpl* self = static_cast<EmThreadImpl*>(instance);
    do {
        if ((self->m_flags & 1) && self->m_event) {
            self->m_status = 3;
            self->m_event->Wait();
        }
        self->m_status = self->m_control.stop_requested ? 4 : 1;
    } while (!self->m_task->Run(&self->m_control));
    self->m_status = 2;
    _endthreadex(self->m_control.exit_code);
    return self->m_control.exit_code;
}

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
