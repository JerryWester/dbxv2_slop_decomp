#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmCamera;
class EmDrawContext;
class EmMaterialContainer;
struct EmMatrix;

// GUESS: concrete trace instance interface (observed from DBXV2 Game/Vfx/Trace).
class TraceObject {
public:
    virtual void SetDelta(float delta) = 0;               // [0] +0x00
    virtual void vf01() = 0;                              // [1] +0x08
    virtual void SetMatrix(const EmMatrix& matrix) = 0;   // [2] +0x10
    virtual const EmMatrix& GetWorldMatrix() const = 0;   // [3] +0x18
    virtual int GetDuration() const = 0;                  // [4] +0x20
    virtual void vf05() = 0;                              // [5] +0x28
    virtual void vf06() = 0;                              // [6] +0x30
    virtual void vf07() = 0;                              // [7] +0x38
    virtual int IsFinished() const = 0;                   // [8] +0x40
};

struct TraceCreateDesc;

// GUESS: four-pool count report returned by GetUsedCounts/GetPeakCounts/GetCapacities.
struct TraceCounts {
    unsigned int pool0;
    unsigned int pool1;
    unsigned int pool2;
    unsigned int pool3;
};

class XGCORE_API IEmTraceEngine {
public:
    IEmTraceEngine();
    IEmTraceEngine(const IEmTraceEngine&);

    virtual void Initialize() = 0;                                                             // [0]  +0x00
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
