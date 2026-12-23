#pragma once
#include "XG/Singleton.h"
#include "XG/Monitor.h"
#include <cstdint>
#include <vector>

struct MobVfxParam;

namespace XG {
namespace Eva { class EmCamera; }
namespace Job { struct QueuePrefix; }
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Vfx {
class Effect;
class IVfxOwner;
class ResourceContainer;
struct AlternateSource;
struct CreatedEffectRef;
struct EffectSfix32;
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

    // GUESS: every name of this group. `type` is the kind of an effect file
    // (ResourceContainer::m_type) and `id` its number inside that kind; the
    // type 3 stands for a skill and is looked up in the skill table first.
    void Release();                                                          // 0x140963ad0
    void Init();                                                             // 0x1409642e0
    void Update();                                                           // 0x140964390
    int GetIdByName(unsigned int type, const char* name);                    // 0x140963df0
    void Request(int type, int id, int pool_count, int set_current, unsigned int load_flags);  // 0x1409644b0
    void RequestByName(int type, const char* name, int pool_count, int set_current, unsigned int load_flags);  // 0x1409646d0
    void RequestAlternate(const AlternateSource* source, int type, int id);            // 0x1409647b0
    void Unload(int type, int id, bool is_skill);                            // 0x1409648b0
    void UnloadByName(int type, const char* name);                           // 0x1409648d0
    void UnloadAlternate(int type, int id, bool is_skill);                   // 0x140964ce0
    int IsRequested(int type, int id, int alternate);                        // 0x1409640c0
    int IsReady(int type, int id, int alternate);                            // 0x140964320
    int IsAllReady();                                                        // 0x140964350
    Effect* FindEffect(IVfxOwner* owner, int mask);                          // 0x140963f20
    EffectSfix32 GetFrame11(const std::vector<CreatedEffectRef>& effects, IVfxOwner* owner);  // 0x140964030
    EffectSfix32 GetFrame12(const std::vector<CreatedEffectRef>& effects, IVfxOwner* owner);  // 0x140963fa0
    void Resume(int type);                                                   // 0x140964d00
    void Pause(int type);                                                    // 0x140964ff0
    void ClearFlag4(const MobVfxParam* param, int type, int id);             // 0x140964ea0
    void ClearFlag4(int type);                                               // 0x140964ee0
    void ClearFlag4(IVfxOwner* owner);                                       // 0x140964f70
    void SetFlag4(const MobVfxParam* param, int type, int id);               // 0x1409640e0
    void SetFlag4(int type);                                                 // 0x140964120
    void SetFlag4(IVfxOwner* owner);                                         // 0x1409641b0
    void SetValue5c(int value);                                              // 0x140964d90
    void SetQueues(Job::QueuePrefix* update, Job::QueuePrefix* draw, void* context);  // 0x140964df0
    void Forward01();                                                        // 0x1409651c0

    // Keep the older opaque Lobby owner view usable without changing its body.
    void Unregister(void* owner) { Func964270(static_cast<IVfxOwner*>(owner)); }

private:
    typedef void (*SpawnCallback)(const MobVfxParam*, int, int, int*, int, int, void*);
    ManagerEntry* FindEntry(int type, int id, int mode);
    ResourceContainer* FindContainer(int type, int id, int alternate);        // 0x140965220
    int ResolveId(int type, int id, int fallback) const;
    void Remove(int type, int id, bool is_skill, bool alternate);            // 0x140964b30
    std::intptr_t HasQueues() const { return m_update_queue && m_draw_queue && m_context; }
    Battle::CharacterFileHandle* m_file;                // +0x08
    std::vector<ResourceContainer*> m_resources;       // +0x10
    std::vector<ManagerEntry*> m_entries;              // +0x28
    Job::QueuePrefix* m_update_queue;                 // +0x40
    Job::QueuePrefix* m_draw_queue;                   // +0x48
    void* m_context;                                  // +0x50
    int m_current_id;                                 // +0x58
    int m_value5c;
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
