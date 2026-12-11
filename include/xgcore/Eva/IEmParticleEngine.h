#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmDrawContext;

// GUESS: particle instance interface (observed from DBXV2 Game/Vfx/Particle).
class ParticleObject {
public:
    virtual void vf00() = 0;                          // [0] +0x00
    virtual void vf01() = 0;                          // [1] +0x08
    virtual void vf02() = 0;                          // [2] +0x10
    virtual void SetDelta(float delta) = 0;           // [3] +0x18
    virtual void vf04() = 0;                          // [4] +0x20
    virtual void SetFlags(unsigned int flags) = 0;    // [5] +0x28
    virtual unsigned int GetFlags() const = 0;        // [6] +0x30
    virtual int IsFinished() const = 0;               // [7] +0x38
};

// GUESS: particle engine interface (31 slots; calls observed from DBXV2 Game/Vfx/Particle).
class XGCORE_API IEmParticleEngine {
public:
    IEmParticleEngine();
    IEmParticleEngine(const IEmParticleEngine&);

    virtual void vf00() = 0;                                                       // [0]  +0x00
    virtual ~IEmParticleEngine();                                                  // [1]  +0x08
    virtual void vf02() = 0;                                                       // [2]  +0x10
    virtual void vf03() = 0;                                                       // [3]  +0x18
    virtual void vf04() = 0;                                                       // [4]  +0x20
    virtual void vf05() = 0;                                                       // [5]  +0x28
    virtual void vf06() = 0;                                                       // [6]  +0x30
    virtual void RemoveParticle(ParticleObject* particle) = 0;                     // [7]  +0x38
    virtual void vf08() = 0;                                                       // [8]  +0x40
    virtual void StopParticle(ParticleObject* particle) = 0;                       // [9]  +0x48
    virtual void vf10() = 0;                                                       // [10] +0x50
    virtual void UpdateParticle(ParticleObject* particle) = 0;                     // [11] +0x58
    virtual void vf12() = 0;                                                       // [12] +0x60
    virtual void DrawParticle(ParticleObject* particle, EmDrawContext* ctx) = 0;   // [13] +0x68
    virtual void vf14() = 0;                                                       // [14] +0x70
    virtual void vf15() = 0;                                                       // [15] +0x78
    virtual void vf16() = 0;                                                       // [16] +0x80
    virtual void vf17() = 0;                                                       // [17] +0x88
    virtual void vf18() = 0;                                                       // [18] +0x90
    virtual void vf19() = 0;                                                       // [19] +0x98
    virtual void vf20() = 0;                                                       // [20] +0xa0
    virtual void vf21() = 0;                                                       // [21] +0xa8
    virtual void vf22() = 0;                                                       // [22] +0xb0
    virtual void DebugDrawParticle(ParticleObject* particle, EmDrawContext* ctx) = 0;  // [23] +0xb8
};

}  // namespace Eva
}  // namespace XG
