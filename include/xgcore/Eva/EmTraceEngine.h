#pragma once
// The engine behind IEmTraceEngine. GUESS: all names; see Eva/EmTrace.h.
#include <forward_list>
#include <map>
#include "Eva/EmCamera.h"
#include "Eva/EmHandlePool.h"
#include "Eva/EmTrace.h"
#include "Eva/EmTracePool.h"
#include "XG/FixedSizeAllocator.h"

namespace XG {
namespace Eva {

struct EmColor32;

// STL allocator over a FixedSizeAllocator that owns every node it is given.
template <class T>
class FixedSizeNodeAllocator {
public:
    typedef T value_type;

    explicit FixedSizeNodeAllocator(FixedSizeAllocator* allocator) : m_allocator(allocator) {}
    template <class U>
    FixedSizeNodeAllocator(const FixedSizeNodeAllocator<U>& other) : m_allocator(other.m_allocator) {}

    T* allocate(size_t) { return static_cast<T*>(m_allocator->Allocate()); }
    void deallocate(T* p, size_t) { m_allocator->Deallocate(p); }

    template <class U>
    bool operator==(const FixedSizeNodeAllocator<U>& other) const { return m_allocator == other.m_allocator; }
    template <class U>
    bool operator!=(const FixedSizeNodeAllocator<U>& other) const { return m_allocator != other.m_allocator; }

    FixedSizeAllocator* m_allocator;
};

typedef std::forward_list<EmTraceSamplers*, FixedSizeNodeAllocator<EmTraceSamplers*> > EmTraceSamplersList;

// Trace data registered for use with a material container.
struct EmTraceResource {
    EmTraceResource() : materials(nullptr), type(0), samplers(nullptr), references(1) {}

    EmMaterialContainer* materials;  // 0x00
    short type;                      // 0x08
    EmTraceSamplersList* samplers;   // 0x10 one per emitter, in order
    unsigned int references;         // 0x18
};

typedef std::pair<const EMT_HEADER*, EmMaterialContainer*> EmTraceResourceKey;
typedef std::map<EmTraceResourceKey, EmTraceResource, std::less<EmTraceResourceKey>,
                 FixedSizeNodeAllocator<std::pair<const EmTraceResourceKey, EmTraceResource> > >
    EmTraceResourceMap;

// A cross section of a curved strip.
struct EmTraceSection {
    EmVector up;         // 0x00 up and side have the length of half the width
    EmVector side;       // 0x10
    EmVector direction;  // 0x20
    EmVector position;   // 0x30
};

// Key pair around a time.
struct EmTraceKeySpan {
    int first;        // 0x00
    int second;       // 0x04
    int first_time;   // 0x08
    int second_time;  // 0x0c
};

// What the elements of a node work with.
struct EmTraceContext {
    float step;                     // 0x00 frames
    float seconds;                  // 0x04
    const EmTraceElement* element;  // 0x08
    EmVector origin;                // 0x10 world position of the trace
    EmMatrix base;                  // 0x20
    EmMatrix node;                  // 0x60
};
static_assert(sizeof(EmTraceContext) == 0xa0, "EmTraceContext size");

class EmTraceEngine : public IEmTraceEngine {
public:
    EmTraceEngine() throw();
    ~EmTraceEngine() override;

    void Initialize(const EmTraceEngineDesc* desc) override;
    void Finalize() throw() override;
    TraceObject* CreateTrace(const void* data, EmMaterialContainer* material,
                             void* owner, float scale, int flags) override;
    void RemoveTrace(TraceObject* trace) override;
    void StopTrace(TraceObject* trace) override;
    void UpdateTrace(TraceObject* trace, const EmCamera* camera) override;
    void DrawTrace(TraceObject* trace, EmDrawContext* context) override;
    void SetFrameRate(float fps) override;
    int IsInitialized() const override;
    void RegisterResource(int type, EmMaterialContainer* material, const void* data) override;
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
    typedef void (EmTraceEngine::*ElementFunction)(EmTraceNode* node, const EmTraceContext* context);

    int allocateNodes(EmTraceEmitter* emitter);
    void advance(EmTraceEmitter* emitter, EmTrace* trace);
    void initializeNode(EmTraceEmitter* emitter, EmTrace* trace, const EmCamera* camera);
    int mergeNewest(EmTraceEmitter* emitter);
    void calcTangent(EmTraceEmitter* emitter, int index);
    void calcEndTangents(EmTraceEmitter* emitter);
    void calcSides(EmTraceNode* node);
    void setTextures(EmDrawContext* context, EmTraceEmitter* emitter);
    const EMT_UV_KEY* findUvKey(const EMT_UV_SEQUENCE* sequence, int* time);
    int updateAge(EmTraceNode* node, const int* step, EmTraceEmitter* emitter);
    void animate(EmVector* out, const EMT_ANIMATION* animation, const int* times);
    void updateUv(EmTraceEmitter* emitter, const int* step);
    void faceCamera(EmTraceEmitter* emitter, int index, const EmCamera* camera);
    void findKeys(EmTraceKeySpan* out, const int* time, const EMT_TRACK* track);

    void applyVelocity(EmTraceNode* node, const EmTraceContext* context);
    void applyAcceleration(EmTraceNode* node, const EmTraceContext* context);
    void applyPointVelocity(EmTraceNode* node, const EmTraceContext* context);
    void applyPointAcceleration(EmTraceNode* node, const EmTraceContext* context);
    void applyWave(EmTraceNode* node, const EmTraceContext* context);
    void applyVortex(EmTraceNode* node, const EmTraceContext* context);

    void clearResources();
    void createSamplers(EmTraceResource* resource, const EMT_HEADER* data);
    void releaseSamplers(EmTraceResource* resource);
    static void releaseResource(EmTraceResource* resource);

    // Vertex builders, by EMT_EMITTER::shape. The curved ones sweep an outline
    // along the strip. Defined in Eva/EmTraceVertex.cpp.
    template <int SHAPE>
    void drawStrip(EmDrawContext* context, EmTraceEmitter* emitter);
    template <int SHAPE>
    void drawCurvedStrip(EmDrawContext* context, EmTraceEmitter* emitter);
    template <int SHAPE>
    void buildStrip(unsigned char* vertex, const EmTraceEmitter* emitter);
    template <int SHAPE>
    void buildCurvedStrip(unsigned char* vertex, const EmTraceEmitter* emitter);
    void buildCurvedIndices(unsigned short* index, const EmTraceEmitter* emitter);
    void blendColor(EmColor32* out, const EmVector& a, const EmVector& b, float weight_a, float weight_b);
    void calcSection(EmTraceSection* out, const EmTraceNode* node);
    void calcSection(EmTraceSection* out, const EmTraceNode* a, const EmTraceNode* b, const float* weights);

    EmTracePool<EmTrace> m_traces;              // 0x008
    EmTracePool<EmTraceEmitter> m_emitters;     // 0x0b8
    EmTracePool<EmTraceNode> m_nodes;           // 0x168
    EmTracePool<EmTraceElement> m_elements;     // 0x218
    EmTracePool<EmTraceSamplers> m_samplers;    // 0x2c8
    float m_frame_step;                         // 0x378
    int m_unk37c;                               // 0x37c
    int m_initialized;                          // 0x380
    unsigned int m_debug_flags;                 // 0x384
    EmCriticalSection m_cs;                     // 0x388
    ElementFunction m_element_functions[6];     // 0x3b0
    EmTraceResourceMap* m_resources;            // 0x3e0
    FixedSizeAllocator* m_resource_allocator;   // 0x3e8
    FixedSizeAllocator* m_samplers_allocator;   // 0x3f0
};
static_assert(sizeof(EmTraceEngine) == 0x3f8, "EmTraceEngine size");

}  // namespace Eva
}  // namespace XG
