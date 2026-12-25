#pragma once
#include "Eva/EmMath.h"
#include "Eva/IEmVfxOwner.h"
#include "Game/Vfx/Effect.h"

namespace XG {
namespace Game {
namespace Vfx {

// Existing inline defaults remain for current derived source views. Native
// IVfxOwner has pure entries where some of these bodies remain; those body
// contracts and native abstractness are unresolved.
// Slots 2/3/8/9 expose opaque outputs and an unsigned node caller view; original
// nominal output types and alignment remain unrecovered (#1240).
class IVfxOwner : public Eva::IEmVfxOwner {
public:
    virtual int vf00(void* arg) { return -1; }                                        // [0]  +0x00
    virtual void GetMatrix(Eva::EmMatrix& out) const {}                               // [1]  +0x08
    virtual void vf02(void* out, unsigned int node) {}                                            // [2]  +0x10
    virtual void vf03(void* out, unsigned int node) {}                                            // [3]  +0x18
    virtual int vf04() const { return 0; }                                            // [4]  +0x20
    virtual ~IVfxOwner();                                                             // [5]  +0x28  0x1400bfd60
    virtual int vf06(void* arg) { return -1; }                                        // [6]  +0x30
    virtual void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) {}       // [7]  +0x38
    virtual void vf08(void* out, unsigned int node) {}                                                            // [8]  +0x40
    virtual void vf09(void* out, unsigned int node) {}                                                            // [9]  +0x48
    virtual void vf10(Eva::EmVector& out) {}                                          // [10] +0x50
    virtual void vf11(Eva::EmVector& out) {}                                          // [11] +0x58
    virtual void vf12(Eva::EmVector& out) {                                      // [12] +0x60  rotation
        _mm_storeu_ps(&out.x, _mm_loadu_ps(&Eva::EmMathConst::qIdentity.x));
    }
    virtual EffectSfix32 GetMotionStep() { return EffectSfix32(0); }                  // [13] +0x68
    virtual int vf14() { return 0; }                                                  // [14] +0x70
    virtual void vf15(Eva::EmVector& out) {}                                          // [15] +0x78
    virtual void vf16(Eva::EmVector& out, int node) {}                                          // [16] +0x80
    virtual void* vf17() { return nullptr; }                                          // [17] +0x88
    virtual int IsVisible() { return 0; }                                             // [18] +0x90
    virtual int IsMotionSyncEnabled() { return 0; }                                   // [19] +0x98
    virtual short GetMotionStartFrame() { return 0; }                                 // [20] +0xa0
    virtual short GetMotionMaxFrame() { return 0; }                                   // [21] +0xa8
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
