#pragma once
#include <list>
#include <vector>

#include "Eva/EmMath.h"
#include "Job/Helper.h"
#include "XG/Monitor.h"

namespace XG {
namespace PostFx {
struct PostFxState_Yebis;
}
namespace Game {
namespace Vfx {
class IVfxOwner;
}
namespace Pe {

class Actor;
struct EffectFile;
class Resource;

// GUESS: field names, from the callers in Game/Battle.
struct EffectParam {
    int id;                 // 0x00
    Vfx::IVfxOwner* owner;  // 0x08
    int bone;               // 0x10
    Eva::EmVector position; // 0x20
    const EffectFile* file; // 0x30 the shared file when it is null
    unsigned int screen;    // 0x38 of the split screen
    int value3c;
};
static_assert(sizeof(EffectParam) == 0x40, "Pe::EffectParam size");

// Plays the effects: a pool of 32 actors, the list of those in use ordered by
// priority, and a copy of the post effect states the actors change. The name
// comes from the RTTI of its job functor. GUESS: names of the functions.
class Runtime : public Job::Helper {
public:
    enum { kActorCount = 32 };

    explicit Runtime(Resource* resource);
    ~Runtime();
    void Apply();
    void Stop(Vfx::IVfxOwner* owner);
    void Reset();
    void sub_14079ccf0(Vfx::IVfxOwner* owner);
    void Detach(Vfx::IVfxOwner* owner);
    void RegisterJobs(Job::QueuePrefix* actor_queue0, Job::QueuePrefix* queue, Job::QueuePrefix* actor_queue1);
    void SetActive(int active);
    void Play(const EffectParam& param);
    void sub_14079d1d0();

private:
    void Update(Job::HandlePrefix* job);
    void RestoreStates();
    void ReleaseActors();  // GUESS: inlined twice

    Actor* m_actors;                       // 0x18
    std::vector<Actor*> m_free;            // 0x20 the first m_used entries are taken
    unsigned short m_used;                 // 0x38
    std::list<Actor*> m_playing;           // 0x40
    PostFx::PostFxState_Yebis* m_states;   // 0x50 one for every screen
    Monitor m_monitor;                     // 0x58
};
static_assert(sizeof(Runtime) == 0x80, "Pe::Runtime size");

}  // namespace Pe
}  // namespace Game
}  // namespace XG
