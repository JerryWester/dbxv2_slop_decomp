#pragma once
#include <list>

// The Windows headers define interface as struct; HandlePrefix has a member with that name.
#pragma push_macro("interface")
#undef interface

namespace XG {
namespace Job {
struct QueuePrefix;
// GUESS: view names. Reviewed calls use context id slot2, target slot3 and
// detach slot5; the other slots and complete object remain unknown.
struct HandlePrefix {
    struct Interface {
        void* unknown_slots00[2];
        unsigned int (*context_id)(HandlePrefix* self);
        void* (*target)(HandlePrefix* self);
        void (*set_active)(HandlePrefix* self, int active);
        void (*detach)(HandlePrefix* self);
    };
    const Interface* interface;
    unsigned int GetContextId() { return interface->context_id(this); }
    void* GetTarget() { return interface->target(this); }
    void SetActive(int active) { interface->set_active(this, active); }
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
    void Clear();
    // GUESS: detaches the handle, then removes its entries from this list.
    void Remove(HandlePrefix* handle);
    template <class T>
    HandlePrefix* RegisterJob(QueuePrefix* queue, T* receiver, void (T::*callback)(HandlePrefix*), void* owner);
    template <class T>
    inline HandlePrefix* RegisterJobImpl(QueuePrefix* queue, T* receiver, void (T::*callback)(HandlePrefix*), void* owner);
    void SetActive(int active) {
        if (m_state != active) {
            m_state = active;
            for (std::list<HandlePrefix*>::iterator it = m_jobs.begin(); it != m_jobs.end(); ++it) {
                (*it)->SetActive(active);
            }
        }
    }
protected:
    std::list<HandlePrefix*> m_jobs;
    int m_state;
};
}  // namespace Job
}  // namespace XG

#pragma pop_macro("interface")
