#include "XG/Heap.h"
#include "Eva/IEmTraceEngine.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

namespace {

// GUESS: layout of the 0xb0-byte trace pool sub-object constructed by sub_1800918f0
// and destroyed by sub_180091740.
struct TracePool {
    TracePool();
    ~TracePool() throw();

    unsigned char opaque00[0xa0];
    unsigned int capacity;
    unsigned int used;
    unsigned int peak;
    unsigned int pad_ac;
};
static_assert(sizeof(TracePool) == 0xb0, "TracePool size");

struct TraceEmitterItem {
    unsigned char opaque00[0x8c];
    int state;
    unsigned char opaque90[0x20];
};
static_assert(sizeof(TraceEmitterItem) == 0xb0, "TraceEmitterItem size");

struct TraceHeader {
    unsigned char opaque00[0x0c];
    short count;
};

struct TraceObjectLayout : public TraceObject {
    unsigned char opaque08[0x90];
    TraceEmitterItem* items;  // +0x98
    TraceHeader* header;      // +0xa0
};

}  // namespace

// GUESS: concrete trace engine implementation. Heavy engine methods remain external;
// this TU implements the interface lifecycle, singleton, getters/setters, and StopTrace.
class EmTraceEngine : public IEmTraceEngine {
public:
    EmTraceEngine() throw();
    ~EmTraceEngine() override;

    void Initialize() override;
    void Finalize() throw() override;
    TraceObject* CreateTrace(const void* data, EmMaterialContainer* material,
                             void* owner, float scale, int flags) override;
    void RemoveTrace(TraceObject* trace) override;
    void StopTrace(TraceObject* trace) override;
    void UpdateTrace(TraceObject* trace, const EmCamera* camera) override;
    void DrawTrace(TraceObject* trace, EmDrawContext* context) override;
    void SetFrameRate(float fps) override;
    int IsInitialized() const override;
    void RegisterResource(int flag, EmMaterialContainer* material, const void* data) override;
    void UnregisterResource(EmMaterialContainer* material, const void* data) override;
    void SetDebugDrawFlags(unsigned int flags) override;
    void EnableDebugDrawFlags(unsigned int flags, int enable) override;
    void GetUsedCounts(TraceCounts* counts) const override;
    void GetPeakCounts(TraceCounts* counts) const override;
    void GetCapacities(TraceCounts* counts) const override;
    unsigned int GetDebugDrawFlags() const override;
    void DebugDrawTrace(TraceObject* trace, EmDrawContext* context, int a, int b) override;
    void vf18() override;

private:
    TracePool m_pool0;             // +0x008
    TracePool m_pool1;             // +0x0b8
    TracePool m_pool2;             // +0x168
    TracePool m_pool3;             // +0x218
    TracePool m_pool4;             // +0x2c8
    float m_frame_step;            // +0x378
    int m_unk37c;                  // +0x37c
    int m_initialized;             // +0x380
    unsigned int m_debug_flags;    // +0x384
    EmCriticalSection m_cs;        // +0x388
    void* m_callbacks[6];          // +0x3b0
    void* m_unk3e0;                // +0x3e0
};
static_assert(sizeof(EmTraceEngine) == 0x3e8, "EmTraceEngine size");

IEmTraceEngine::IEmTraceEngine(const IEmTraceEngine&) {}
IEmTraceEngine::~IEmTraceEngine() {}

IEmTraceEngine* IEmTraceEngine::Instantiate(const char*, int, const char*) {
    return GetInstance();
}

IEmTraceEngine* IEmTraceEngine::GetInstance() {
    static EmTraceEngine s_instance;
    return &s_instance;
}

EmTraceEngine::~EmTraceEngine() {
    Finalize();
}

void EmTraceEngine::StopTrace(TraceObject* trace) {
    if (!trace) return;
    TraceObjectLayout* obj = static_cast<TraceObjectLayout*>(trace);
    for (int i = 0; i < obj->header->count; ++i) {
        obj->items[i].state = 0;
    }
}

void EmTraceEngine::SetFrameRate(float fps) {
    m_frame_step = 1.0f / fps;
}

int EmTraceEngine::IsInitialized() const {
    return m_initialized;
}

void EmTraceEngine::SetDebugDrawFlags(unsigned int flags) {
    m_debug_flags = flags;
}

void EmTraceEngine::EnableDebugDrawFlags(unsigned int flags, int enable) {
    if (enable) {
        m_debug_flags |= flags;
    } else {
        m_debug_flags &= ~flags;
    }
}

void EmTraceEngine::GetUsedCounts(TraceCounts* counts) const {
    counts->pool0 = m_pool0.used;
    counts->pool1 = m_pool1.used;
    counts->pool2 = m_pool2.used;
    counts->pool3 = m_pool3.used;
}

void EmTraceEngine::GetPeakCounts(TraceCounts* counts) const {
    counts->pool0 = m_pool0.peak;
    counts->pool1 = m_pool1.peak;
    counts->pool2 = m_pool2.peak;
    counts->pool3 = m_pool3.peak;
}

void EmTraceEngine::GetCapacities(TraceCounts* counts) const {
    counts->pool0 = m_pool0.capacity;
    counts->pool1 = m_pool1.capacity;
    counts->pool2 = m_pool2.capacity;
    counts->pool3 = m_pool3.capacity;
}

unsigned int EmTraceEngine::GetDebugDrawFlags() const {
    return m_debug_flags;
}

}  // namespace Eva
}  // namespace XG
