#pragma once
#include "XG/Heap.h"
#include "Job/Helper.h"

namespace XG { namespace Job {
// Abstract interface prefix: deleting destructor0 and invocation1. Derived
// Functor<T> stores its receiver at+8. Callback name/handle view are guesses;
// concrete queue ownership and derived member-pointer representation are open.
class IFunctor {
public:
    virtual ~IFunctor() {}
    virtual void Invoke(HandlePrefix* job) = 0;
};
static_assert(sizeof(IFunctor) == 8, "observed abstract base prefix");
}}
