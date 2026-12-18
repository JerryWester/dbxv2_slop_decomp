#pragma once

namespace XG { namespace Game { namespace Battle {

class Mob;

namespace Shot {

// Abstract projectile/beam actor interface managed by Shot::Runtime.
// Exact vtable slot layout recovered from Shot::Manager, Shot::Runtime, and NeBattleShotAttrAttack:
//   [0]  +0x000: vf00()                              - per-frame job tick (RunActorJob 0x1402607a0)
//   [1]  +0x008: vf01(Mob* owner, int arg)           - cancel/update hook (36-shot cap & Runtime::Update)
//   [2]  +0x010: vf02(Mob*, float, float)            - SetTimeScale / SetSpeedScale
//   [4]  +0x020: vf04(Mob* owner)                    - CancelByOwner
//   [5]  +0x028: vf05(void* havokWorld)              - Init / attach Havok world
//   [14] +0x070: int vf14()                          - IsActive (CollectFinishedActors & ApplyHitReaction)
//   [15] +0x078: int vf15()                          - IsExpiredOrExcluded (FindActor & CountByOwner)
//   [30..33] +0x0f0..+0x108: int vf30..33()          - GetCategory/GetId/GetBsaIndex/GetKey
//   [38] +0x130: vf38(const void* pkt)               - OnHitReaction
//   [40] +0x140: virtual ~IActor()                   - vector/scalar deleting destructor (0x14025fac0)
class IActor {
public:
    virtual void vf00() = 0;
    virtual void vf01(Mob* owner, int arg) = 0;
    virtual void vf02(Mob* owner, float scale, float duration) = 0;
    virtual void vf03() = 0;
    virtual void vf04(Mob* owner) = 0;
    virtual void vf05(void* havokWorld) = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual int vf14() = 0;
    virtual int vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual int vf30() = 0;
    virtual int vf31() = 0;
    virtual int vf32() = 0;
    virtual int vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38(const void* pkt) = 0;
    virtual void vf39() = 0;
    virtual ~IActor() {}
};

class Manager;

}}}}
