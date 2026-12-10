#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {
class IEmParticleEngine;

// GUESS: virtual method names and the two opaque creation-input types.
// The complete eight-slot ABI is reviewed in #395; creation forwards both
// pointer-width inputs without interpreting them. This is not the concrete
// singleton's layout or a recovery of the particle-engine interface.
class XGCORE_API IEmParticleEngineHolder {
public:
    IEmParticleEngineHolder();
    IEmParticleEngineHolder(const IEmParticleEngineHolder& other);
    virtual void Uninstantiate() {}  // Existing folded exported empty-body alias.
    virtual ~IEmParticleEngineHolder();
    virtual IEmParticleEngine* CreateEngine(const char* name, void* input1, void* input2) = 0;
    virtual void RemoveEngine(IEmParticleEngine* engine) = 0;
    virtual void ClearEngines() = 0;
    virtual unsigned int GetEngineCount() = 0;
    virtual IEmParticleEngine* GetEngine(unsigned int index) = 0;
    virtual IEmParticleEngine* FindEngine(const char* name) = 0;

    static IEmParticleEngineHolder* Instantiate(const char* name, int line, const char* file);
    // Concrete lifetime is defined in the owning TU; engine services remain external.
    static IEmParticleEngineHolder* GetInstance();
};
}  // namespace Eva
}  // namespace XG
