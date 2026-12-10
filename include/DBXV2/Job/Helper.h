#pragma once
#include <list>

namespace XG {
namespace Job {
// GUESS: view name. Only slot five's detach call is used by this source;
// no declarations are invented for the unknown methods or complete object.
struct HandlePrefix {
    struct Interface {
        void* unknown_slots00[5];
        void (*detach)(HandlePrefix* self);
    };
    const Interface* interface;
    void Detach() { interface->detach(this); }
};

// RTTI identifies the nonpolymorphic Helper base. Observed prefix: a 16-byte
// SDK list plus a 32-bit state initialized to one; wider API remains external.
class Helper {
public:
    Helper();
    ~Helper();
protected:
    std::list<HandlePrefix*> m_jobs;
    int m_state;
};
}  // namespace Job
}  // namespace XG
