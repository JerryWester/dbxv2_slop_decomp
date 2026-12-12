#pragma once
#include "XG/Singleton.h"
#include "Eva/EmTask.h"
#include <vector>
#include <cstddef>

namespace XG { namespace Game { namespace Sound {
class Handle;

// RTTI: System : Singleton<System>. Startup allocates 0x1a4c0 bytes.
// Only the fields used by the recovered update/query API are typed here.
// The bank/cache storage and both owning resource lists remain opaque;
// constructor/destructor definitions require a separate ownership review.
class System : public Singleton<System> {
public:
    System();
    ~System() override;
    void UpdateIfReady();
    void Update();
    Handle* GetHandle(int index);
    Handle* FindHandle(int cue);
    std::size_t GetHandleCount() const;
    float GetCategoryVolume(int category) const;
    int IsBankLoaded(int bank) const;
    int AreAllHandlesStopped();

private:
    struct PlayerSlot {
        void* player;       // +0x00
        int bank;           // +0x08; reset to -1
        int unknown0c;      // +0x0c; reset to 0
        int references;     // +0x10
        int unknown14;      // +0x14; not initialized by the reviewed constructor
    };
    Eva::EmTask m_task;                  // +0x08
    int m_initialized;                  // +0x10
    int m_muted;                        // +0x14
    unsigned char m_bank_cache[0x17758 - 0x18];
    void* m_banks[0x28b];               // +0x17758
    unsigned char m_resource_lists[0x20]; // +0x18bb0: two owning list representations
    std::vector<Handle*> m_handles;      // +0x18bd0
    std::vector<Handle*> m_retired;      // +0x18be8
    PlayerSlot m_players[0x100];         // +0x18c00
    int m_state;                        // +0x1a400
    float m_category_volumes[5];         // +0x1a404
    int m_group_enabled[8];             // +0x1a418
    float m_group_volumes[8];            // +0x1a438
    unsigned char m_unknown1a458[0x50];
    int m_bank_types[5];                 // +0x1a4a8
};
static_assert(sizeof(System) == 0x1a4c0, "native allocation extent");
}}}
