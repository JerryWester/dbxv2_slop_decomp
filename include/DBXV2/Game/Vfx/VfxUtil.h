#pragma once
#include "Game/Vfx/Effect.h"
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Vfx {

// Helpers that find the place of an effect. GUESS: all names.

// Where the effect sits (SpawnEntry::m_attach_type).
enum { kAttachBone = 2, kAttachCamera = 3 };

// SpawnEntry::m_flags20, copied to Effect::m_flagsA4.
enum { kFollowPosition = 1, kFollowRotation = 2, kOnGround = 8, kUseOffset = 0x20 };

// Looks up a bone of the owner. "b_C_Hand", the middle of the two hands, gives
// the bones of both hands (or lower arms) in a and b and returns 1.
int FindOwnerBone(IVfxOwner* owner, const char* name, int* bone, int* a, int* b);  // 0x140969b10

// The point one unit in front of the camera; 0 without a camera.
int PlaceBeforeCamera(Eva::EmVector* position);  // 0x140969d90

// The place of a bone, of the middle of two or, without a bone, of the owner.
int GetOwnerBonePosition(Eva::EmVector* position, IVfxOwner* owner, int bone, int a, int b, int between);  // 0x140969e70

// What a ray meets; see Battle/PhysChar.
struct EffectRayBody {
    EffectRayBody() : m_unk18(nullptr) { Reset(); }
    void Reset() {
        m_body00 = 0xffffff;
        m_unk04 = 0xffff;
        m_unk08 = 0xffffffff;
        m_surface0c = 0;
        m_unk18 = nullptr;
        m_unk10 = -1;
    }

    unsigned int m_body00;
    unsigned short m_unk04;
    unsigned int m_unk08;
    int m_surface0c;
    int m_unk10;
    void* m_unk18;
};
struct EffectRayHit {
    EffectRayHit() : m_unk68(nullptr) { Reset(); }
    void Reset() {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }

    Eva::EmVector m_pos00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    EffectRayBody m_bodies28[2];
    void* m_unk68;
};
int EffectCastRay(const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* position,
                  Eva::EmVector* normal, EffectRayHit* hit);  // 0x1401441f0

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
