#pragma once
#include "Game/Pe/Resource.h"
#include "Game/Pe/Runtime.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Pe {

// Screen effects of the battle and the lobby. RTTI: Singleton<Manager> base,
// vtable 0x141105fb0. GUESS: names of the functions.
class Manager : public Singleton<Manager> {
public:
    Manager();
    virtual ~Manager() { Release(); }
    void StopAll();
    void Stop(Vfx::IVfxOwner* owner);
    void Stop(Vfx::IVfxOwner* owner, int id);
    void DestroyRuntime();
    void Detach(Vfx::IVfxOwner* owner);
    int IsLoaded() const;
    void Load();
    void Release();
    void RegisterJobs(void* queue0, void* queue1, void* queue2);
    void SetActive(int active);
    void CreateRuntime();
    void Play(const EffectParam& param);
    void sub_14079c5f0();

private:
    Resource* m_resource;  // 0x08
    Runtime* m_runtime;    // 0x10
    void* m_queue0;        // 0x18 GUESS: job queues, handed to every runtime
    void* m_queue1;
    void* m_queue2;
    int m_active;          // 0x30
    int m_unk34;
};
static_assert(sizeof(Manager) == 0x38, "Pe::Manager size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
