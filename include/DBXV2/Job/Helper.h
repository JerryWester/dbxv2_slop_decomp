#pragma once
#include <list>

namespace XG {
namespace Job {
// GUESS: view names. Reviewed calls use context id slot2, target slot3 and
// detach slot5; the other slots and complete object remain unknown.
struct HandlePrefix {
    struct Interface {
        void* unknown_slots00[2];
        unsigned int (*context_id)(HandlePrefix* self);
        void* (*target)(HandlePrefix* self);
        void* unknown_slot04;
        void (*detach)(HandlePrefix* self);
    };
    const Interface* interface;
    unsigned int GetContextId() { return interface->context_id(this); }
    void* GetTarget() { return interface->target(this); }
    void Detach() { interface->detach(this); }
};

// RTTI identifies the nonpolymorphic Helper base. Observed prefix: a 16-byte
// SDK list plus a 32-bit state initialized to one; wider API remains external.
class Helper {
public:
    // No out-of-line constructor exists in the binary; derived constructors
    // (PhotoArtEvent 0x14018be20) inline the list construction and state store.
    Helper() : m_state(1) {}
    ~Helper();
protected:
    std::list<HandlePrefix*> m_jobs;
    int m_state;
};
}  // namespace Job
}  // namespace XG
