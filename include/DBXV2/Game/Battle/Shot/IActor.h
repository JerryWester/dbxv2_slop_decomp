#pragma once

namespace XG { namespace Game { namespace Battle {

class Mob;

namespace Shot {

// Abstract projectile/beam actor interface managed by Shot::Runtime.
// Observed caller slots:
//   [0]  ~IActor()
//   [1]  Cancel(Mob* owner, int arg)  - called when per-owner 36-shot cap overflows
//   [14] IsHitReactable() (+0x70)     - guards ApplyHitReaction (0x14025d6e0)
//   [30..33] GetCategory/GetId/GetBsaIndex/GetKey (+0xf0..+0x108) - NeBattleShotAttrAttack
//   [38] OnHitReaction(const void*) (+0x130) - called by ApplyHitReaction
class IActor {
public:
    virtual ~IActor();
    virtual void vf01(Mob* owner, int arg) = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual int vf14() = 0;
    virtual void vf15() = 0;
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
};

class Manager;

}}}}
