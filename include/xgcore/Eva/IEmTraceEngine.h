#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmCamera;
class EmDrawContext;
class EmMaterialContainer;
class ITraceOwner;
struct EmMatrix;
struct EmVector;

// GUESS: names. The trace instance interface (vtable 0x18034fa80, EmTrace implements it).
class TraceObject {
public:
    virtual void SetDelta(float delta) = 0;                                  // [0] +0x00
    virtual void vf01(const EmVector& position, int move_nodes) = 0;         // [1] +0x08
    virtual void SetMatrix(const EmMatrix& matrix) = 0;                      // [2] +0x10
    virtual const EmMatrix& GetWorldMatrix() const = 0;                      // [3] +0x18
    virtual int GetDuration() const = 0;                                     // [4] +0x20
    virtual void GetBaseMatrix(EmMatrix* out) const = 0;                     // [5] +0x28
    virtual void GetNodeMatrix(EmMatrix* out, int node) const = 0;           // [6] +0x30
    virtual void GetNodePosition(EmVector* out, int node) const = 0;         // [7] +0x38
    virtual int IsFinished() const = 0;                                      // [8] +0x40
    virtual void SetOwner(ITraceOwner* owner) = 0;                           // [9] +0x48
    virtual void SkipTime(float frames) = 0;                                 // [10] +0x50
    virtual void SetVisible(int emitter, int visible) = 0;                   // [11] +0x58
    virtual ~TraceObject() {}                                                // [12] +0x60
};

struct TraceCreateDesc;

// GUESS: four-pool count report returned by GetUsedCounts/GetPeakCounts/GetCapacities.
struct TraceCounts {
    unsigned int pool0;
    unsigned int pool1;
    unsigned int pool2;
    unsigned int pool3;
};

// GUESS: capacities for Initialize.
struct EmTraceEngineDesc {
    EmTraceEngineDesc() : trace_max(32), emitter_max(128), node_max(2048), element_max(4096), unk10(0) {}

    unsigned int trace_max;    // 0x00
    unsigned int emitter_max;  // 0x04
    unsigned int node_max;     // 0x08
    unsigned int element_max;  // 0x0c
    int unk10;                 // 0x10 new traces start without a node
};

class XGCORE_API IEmTraceEngine {
public:
    IEmTraceEngine();
    IEmTraceEngine(const IEmTraceEngine&);

    virtual void Initialize(const EmTraceEngineDesc* desc) = 0;                                // [0]  +0x00
    virtual void Finalize() = 0;                                                               // [1]  +0x08
    virtual TraceObject* CreateTrace(const void* data, EmMaterialContainer* material,
                                     void* owner, float scale, int flags) = 0;                 // [2]  +0x10
    virtual void RemoveTrace(TraceObject* trace) = 0;                                          // [3]  +0x18
    virtual void StopTrace(TraceObject* trace) = 0;                                            // [4]  +0x20
    virtual void UpdateTrace(TraceObject* trace, const EmCamera* camera) = 0;                  // [5]  +0x28
    virtual void DrawTrace(TraceObject* trace, EmDrawContext* context) = 0;                    // [6]  +0x30
    virtual void SetFrameRate(float fps) = 0;                                                  // [7]  +0x38
    virtual int IsInitialized() const = 0;                                                     // [8]  +0x40
    virtual void RegisterResource(int flag, EmMaterialContainer* material, const void* data) = 0;  // [9]  +0x48
    virtual void UnregisterResource(EmMaterialContainer* material, const void* data) = 0;          // [10] +0x50
    virtual void SetDebugDrawFlags(unsigned int flags) = 0;                                    // [11] +0x58
    virtual void EnableDebugDrawFlags(unsigned int flags, int enable) = 0;                     // [12] +0x60
    virtual void GetUsedCounts(TraceCounts* counts) const = 0;                                 // [13] +0x68
    virtual void GetPeakCounts(TraceCounts* counts) const = 0;                                 // [14] +0x70
    virtual void GetCapacities(TraceCounts* counts) const = 0;                                 // [15] +0x78
    virtual unsigned int GetDebugDrawFlags() const = 0;                                        // [16] +0x80
    virtual void DebugDrawTrace(TraceObject* trace, EmDrawContext* context, int a, int b) = 0; // [17] +0x88
    virtual void vf18() = 0;                                                                   // [18] +0x90

    static IEmTraceEngine* GetInstance();
    static IEmTraceEngine* Instantiate(const char* name, int line, const char* file);

protected:
    virtual ~IEmTraceEngine();                                                                 // [19] +0x98
};

}  // namespace Eva
}  // namespace XG
