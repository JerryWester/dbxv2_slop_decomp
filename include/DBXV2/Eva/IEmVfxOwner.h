#pragma once
#include "Eva/EmMath.h"

namespace XG { namespace Eva {

// Six-slot caller ABI view from IVfxOwner and existing derived declarations.
// Native RTTI establishes the +0 ancestor and pure slots; original names,
// nominal parameter types/constness and allocation extent remain unrecovered.
class IEmVfxOwner {
public:
    virtual int vf00(void* arg) = 0;
    virtual void GetMatrix(EmMatrix& out) const = 0;
    virtual void vf02(void* a, void* b) = 0;
    virtual void vf03(void* a, void* b) = 0;
    virtual int vf04() const = 0;
    virtual ~IEmVfxOwner() {}
};

}}  // namespace XG::Eva
