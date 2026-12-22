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
    void Apply();
    void Stop(Vfx::IVfxOwner* owner);
    void Reset();
    void DestroyRuntime();
    void sub_14079c350(Vfx::IVfxOwner* owner);
    void Detach(Vfx::IVfxOwner* owner);
    int IsLoaded() const;
    void Load();
    void Release();
    void RegisterJobs(Job::QueuePrefix* queue0, Job::QueuePrefix* queue1, Job::QueuePrefix* queue2);
    void SetActive(int active);
    void CreateRuntime();
    void Play(const EffectParam& param);
    void sub_14079c5f0();

private:
    Resource* m_resource;  // 0x08
    Runtime* m_runtime;    // 0x10
    Job::QueuePrefix* m_queue0;  // 0x18 handed to every runtime
    Job::QueuePrefix* m_queue1;
    Job::QueuePrefix* m_queue2;
    int m_active;          // 0x30
    int m_unk34;
};
static_assert(sizeof(Manager) == 0x38, "Pe::Manager size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
