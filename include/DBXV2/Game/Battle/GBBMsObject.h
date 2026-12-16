#pragma once
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Minimum lifetime view. Allocation extent, vector meanings and the uncalled
// virtual API remain unrecovered; shared slot implementations stay external.
class GBBMsObject {
public:
    GBBMsObject();
    virtual ~GBBMsObject();
    virtual int UncalledPrimary01();
    virtual void UncalledPrimary02();
protected:
    Eva::EmVector m_vector10;
    Eva::EmVector m_vector20;
};

static_assert(sizeof(GBBMsObject) == 0x30, "minimum observed lifetime view");

}}}
