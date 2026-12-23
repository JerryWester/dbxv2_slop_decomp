#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmMaterialContainer;
// GUESS: names. One running color fade of the engine.
class ColorFadeEffect {
public:
    // Moves the fade on by the step of SetDelta and drops the finished parts.
    virtual void Update() = 0;
    virtual void Draw(EmDrawContext* context) = 0;
    virtual void Stop() = 0;
    virtual void SetDelta(float delta) = 0;
    virtual void SetEnable(int enable) = 0;
    virtual float GetDelta() const = 0;
    virtual int IsFinished() const = 0;
    virtual int IsVisible() const = 0;
    virtual ~ColorFadeEffect() {}
};
struct ColorFadeEffectDescription;

// GUESS: type/field names. The interface passes two 32-bit pool counts.
struct ColorFadeCounts {
    unsigned int first;
    unsigned int second;
};

// GUESS: service names, opaque pointee types and const qualifiers. The complete
// 19-slot order/argument ABIs follow the concrete table and bodies in #397.
class XGCORE_API IEmColorFadeEngine {
public:
    IEmColorFadeEngine();
    IEmColorFadeEngine(const IEmColorFadeEngine&);
    virtual void Uninstantiate();
    virtual ~IEmColorFadeEngine();
    // Uses memory of GetStorageSize bytes, or takes its own from the heap without it.
    virtual int Initialize(const ColorFadeCounts* counts, void* memory) = 0;
    virtual void Finalize() = 0;
    virtual ColorFadeEffect* CreateEffect(const ColorFadeEffectDescription* description) = 0;
    virtual void RemoveEffect(ColorFadeEffect* effect) = 0;
    virtual void ResetEffects() = 0;
    virtual void StopEffects() = 0;
    virtual void UpdateEffects() = 0;
    // Draws the visible effect of the highest priority.
    virtual void DrawEffect(EmDrawContext* context) = 0;
    virtual void RegisterMaterialCallbacks(EmMaterialContainer* container, int flags) = 0;
    virtual void UnregisterMaterialCallbacks(EmMaterialContainer* container) = 0;
    virtual unsigned int GetStorageSize(const ColorFadeCounts* counts) const = 0;
    virtual int IsInitialized() const = 0;
    virtual void GetUsedCounts(ColorFadeCounts* counts) const = 0;
    virtual void GetPeakCounts(ColorFadeCounts* counts) const = 0;
    virtual void GetCapacities(ColorFadeCounts* counts) const = 0;
    virtual void SetName(const char* name) = 0;
    virtual const char* GetName() const = 0;

    static IEmColorFadeEngine* Instantiate(const char* name, int line,
                                         const char* file, void* unused);
};
}  // namespace Eva
}  // namespace XG
