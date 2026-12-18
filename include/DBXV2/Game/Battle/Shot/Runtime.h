#pragma once

#include <cstdint>
#include <list>
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Battle/Shot/Actor.h"
#include "Game/Battle/Shot/IActor.h"
#include "Job/Functor.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

namespace Shot {

class Resource;

// -----------------------------------------------------------------------------
// Shot::Runtime (0x90 bytes, inherits XG::Job::Helper)
// Manages a fixed-size pool of Shot::Actor instances for one loaded Shot::Resource
// bank, schedules per-actor update jobs on JobManager section 0x0e and a cleanup
// sweep job (CollectFinishedActors) on section 0x10, and assigns deterministic
// per-player network keys in blocks of 0x10000.
//
// Pool sizing formula in ctor (0x14025f5a0):
//   poolSize = 40;
//   while (poolSize / 2 < vfxCount) poolSize *= 2;
//   mult = max(resource->m_refCount78, resource->m_loadFlag7c);
//   if (poolSize * mult >= poolSize) poolSize = min(poolSize * mult, 560);
// -----------------------------------------------------------------------------
class Runtime : public Job::Helper {
public:
    static constexpr unsigned int kInitialPoolSize = 40;   // 0x28
    static constexpr unsigned int kMaxPoolSize = 560;      // 0x230
    static constexpr int kActorUpdateJobSection = 0x0e;
    static constexpr int kCleanupJobSection = 0x10;

    explicit Runtime(Resource* resource);                                              // 0x14025f5a0
    ~Runtime();                                                                        // 0x14025f9b0

    void Update(void* arg0, int arg1);                                                 // 0x14025fb50
    void PostUpdate();                                                                 // 0x14025fbe0
    Actor* SpawnShot(int bsaIndex, const Eva::EmVector* pos, const Eva::EmVector* rot,
                     Mob* owner, Mob* target, const Eva::EmMatrix* mat,
                     std::uint16_t flags, int param);                                  // 0x14025fce0
    Actor* SpawnNetShot(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target,
                        int param);                                                    // 0x14025fda0
    void CancelByOwner(Mob* owner);                                                    // 0x14025fe10
    IActor* FindActor(Mob* owner, int index);                                          // 0x14025fe90
    IActor* FindActorByKey(Mob* owner, int key);                                       // 0x14025ff40
    unsigned int CountByOwner(Mob* owner);                                             // 0x14025ffe0
    void SetTimeScale(Mob* owner, float scale, float duration);                        // 0x140260060
    void SetSpeedScale(Mob* owner, float scale, float duration);                       // 0x140260100
    void SetFlag(Mob* owner, int flag);                                                // 0x140260320
    void SetAlpha(Mob* owner, float alpha);                                            // 0x1402603b0
    void Init(void* havokWorld);                                                       // 0x140260440
    void SetHavokWorld(void* havokWorld);                                              // 0x1402604b0

    Actor* AllocateActor(Mob* owner, int* outNetKey);                                  // 0x140260540
    void CollectFinishedActors(Job::HandlePrefix* job);                                // 0x1402606e0
    void RunActorJob(Job::HandlePrefix* job);                                          // 0x1402607a0

    Resource* m_resource18;               // 0x18
    Actor* m_actorArray20;                // 0x20 (XG_NEW Actor[poolSize])
    std::vector<Actor*> m_freePool28;     // 0x28..0x3f (free-stack of pooled actors)
    std::uint16_t m_activeCount40;        // 0x40 (top index into m_freePool28)
    std::uint16_t m_pad42;                // 0x42
    std::uint32_t m_pad44;                // 0x44
    std::list<Actor*> m_activeActors48;   // 0x48..0x57
    int m_nextNetKey58;                   // 0x58 (per-player monotonic key)
    int m_lastLocalPlayerIdx5c;           // 0x5c
    Monitor m_lock60;                     // 0x60..0x87
    int m_unk88;                          // 0x88
    int m_pad8c;                          // 0x8c
};
static_assert(sizeof(Runtime) == 0x90, "Shot::Runtime size");

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
