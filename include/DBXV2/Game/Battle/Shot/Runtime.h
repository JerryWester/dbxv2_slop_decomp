#pragma once

#include <cstdint>
#include <list>
#include <vector>

#include "Eva/EmMath.h"
#include "Game/Battle/Shot/IActor.h"
#include "Job/Functor.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

namespace Shot {

class Resource;
struct ShotNetSpawnPacket;

// Stack parameter block passed from Shot::Runtime::SpawnShot (0x14025fce0) to
// Shot::Actor::Spawn (0x140251430), 0x50 bytes (16-byte aligned for EmVector).
struct alignas(16) ShotSpawnParams {
    int m_bsaIndex00;             // 0x00
    int m_pad04;                  // 0x04
    Mob* m_owner08;               // 0x08
    Mob* m_target10;              // 0x10
    std::uint64_t m_pad18;        // 0x18
    Eva::EmVector m_pos20;        // 0x20
    Eva::EmVector m_rot30;        // 0x30
    const Eva::EmMatrix* m_mat40; // 0x40
    int m_netKey48;               // 0x48
    std::uint16_t m_flags4c;      // 0x4c
    std::uint16_t m_pad4e;        // 0x4e
};
static_assert(sizeof(ShotSpawnParams) == 0x50, "ShotSpawnParams size");

// Concrete pooled projectile/beam actor (0x420 bytes, vtable slot 40 = ~Actor).
// Full BSA timeline execution lives in Shot/Actor (0x1402511f0..); here we expose
// the exact ABI and fields accessed by Shot::Runtime.
class alignas(16) Actor : public IActor {
public:
    Actor();                                                                   // 0x1402511f0
    virtual void vf00() override;
    virtual void vf01(Mob* owner, int arg) override;
    virtual void vf02(Mob* owner, float scale, float duration) override;
    virtual void vf03() override;
    virtual void vf04(Mob* owner) override;
    virtual void vf05(void* havokWorld) override;
    virtual void vf06() override;
    virtual void vf07() override;
    virtual void vf08() override;
    virtual void vf09() override;
    virtual void vf10() override;
    virtual void vf11() override;
    virtual void vf12() override;
    virtual void vf13() override;
    virtual int vf14() override;
    virtual int vf15() override;
    virtual void vf16() override;
    virtual void vf17() override;
    virtual void vf18() override;
    virtual void vf19() override;
    virtual void vf20() override;
    virtual void vf21() override;
    virtual void vf22() override;
    virtual void vf23() override;
    virtual void vf24() override;
    virtual void vf25() override;
    virtual void vf26() override;
    virtual void vf27() override;
    virtual void vf28() override;
    virtual void vf29() override;
    virtual int vf30() override;
    virtual int vf31() override;
    virtual int vf32() override;
    virtual int vf33() override;
    virtual void vf34() override;
    virtual void vf35() override;
    virtual void vf36() override;
    virtual void vf37() override;
    virtual void vf38(const void* pkt) override;
    virtual void vf39() override;
    virtual ~Actor() override;                                                 // 0x140251390 (??_E at 0x14025fac0)

    void Spawn(const ShotSpawnParams* params);                                 // 0x140251430
    void SpawnNet(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target,
                  int netKey);                                                 // 0x140251670
    float GetSpeedMetric(float scale);                                         // 0x140251bd0
    void Deactivate(int arg);                                                  // 0x140251f50
    void SetFlag(Mob* owner, int flag);                                        // 0x140252010
    void InitPool(Resource* resource, int maxNodes, int maxModelGroups,
                  int maxMaterials, Job::HandlePrefix* job);                   // 0x140252030
    void SetAlpha(Mob* owner, float alpha);                                    // 0x140252110
    void SetHavokWorldDynamic(void* havokWorld);                               // 0x1402525a0

    std::uint8_t m_unk08[0x3c0];  // 0x008..0x3c7
    Mob* m_owner3c8;              // 0x3c8
    std::uint8_t m_unk3d0[0x50];  // 0x3d0..0x41f
};
static_assert(sizeof(Actor) == 0x420, "Shot::Actor size");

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
