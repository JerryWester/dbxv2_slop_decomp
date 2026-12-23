#pragma once
#include "XG/Singleton.h"
#include "XG/Monitor.h"
#include <vector>

struct MobVfxParam;

namespace XG {
namespace Eva { class EmCamera; }
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Vfx {
class IVfxOwner;
class ResourceContainer;
struct ManagerEntry;
struct ManagerLayoutChecks;

// C686: the former Lobby::VfxSystem1 and MobVfxSystem caller views.
class Manager : public Singleton<Manager> {
public:
    Manager();
    ~Manager() override;
    const Eva::EmCamera* GetCamera();

    void Func963930(IVfxOwner* owner, unsigned int mask, int mode);
    void Func39D0(int mask);
    void Func963A60(IVfxOwner* owner);
    int Func963B00(IVfxOwner* owner, int type, int id, int fallback);
    int Func963B70(IVfxOwner* owner, int effect, int type, int id, int fallback);
    void Func963C00(const MobVfxParam* param, int type, int id, int arg, short node);
    void Func963CF0(IVfxOwner* owner);
    void Stop(const MobVfxParam* param, int type, int id);
    void Func964270(IVfxOwner* owner);
    void Func49A0();
    void Play(const MobVfxParam* param, int type, int id, int flags, int value, int override_id);

    // Keep the older opaque Lobby owner view usable without changing its body.
    void Unregister(void* owner) { Func964270(static_cast<IVfxOwner*>(owner)); }

private:
    typedef void (*SpawnCallback)(const MobVfxParam*, int, int, int*, int, int, void*);
    ManagerEntry* FindEntry(int type, int id, int mode);
    Battle::CharacterFileHandle* m_file;                // +0x08
    std::vector<ResourceContainer*> m_resources;       // +0x10
    std::vector<ManagerEntry*> m_entries;              // +0x28
    unsigned long long m_unknown40;
    unsigned long long m_unknown48;
    unsigned long long m_unknown50;
    int m_current_id;                                 // +0x58
    int m_unknown5c;
    int m_unknown60;
    Monitor m_monitor;                                // +0x68
    SpawnCallback m_callback;                         // +0x90
    void* m_callback_context;                         // +0x98
    friend struct ManagerLayoutChecks;
};
static_assert(sizeof(Manager) == 0xa0, "owned Manager allocation and fields");
static_assert(alignof(Manager) == 8, "owned Manager alignment");

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
