#pragma once
#include "Eva/EmMath.h"
#include "Game/Battle/ShenronErode.h"
#include "Game/Battle/ShenronErodeBreak.h"
#include "Game/Menu/OggyBase.h"

namespace XG {
namespace Game {
namespace Vfx {
class IVfxOwner;
}

namespace Battle {

// 8-byte entry inside the hit-effect table passed to ShenronErodeBreakEffect::SpawnHitEffects.
// GUESS: struct and member names.
struct ShenronBreakHitEffectEntry {
    short m_vfxId00;       // +0x00 (< 0 = unused)
    short m_subId02;       // +0x02
    signed char m_group04; // +0x04
    unsigned char m_pad05[3];
};
static_assert(sizeof(ShenronBreakHitEffectEntry) == 0x08, "ShenronBreakHitEffectEntry size");

struct ShenronBreakHitEffectTable {
    unsigned char m_pad00[0x10];
    ShenronBreakHitEffectEntry m_entries10[3];  // +0x10..+0x27
};

// RTTI ShenronErodeBreakEffect (vtable 0x140f98190, base Menu::OggyBase, 0x218 bytes):
// manages VFX owners and timed erosion/break VFX playback for a ShenronErodeBreakObject.
// GUESS: non-virtual method and member names.
class ShenronErodeBreakEffect : public Menu::OggyBase {
public:
    explicit ShenronErodeBreakEffect(ShenronErodeBreakObject* object);  // 0x14024f610
    ~ShenronErodeBreakEffect() override;                                // deleting 0x14024f750

    void vf03() override;                                               // 0x14024fc20
    void vf04() override;                                               // 0x14024fa90
    void vf09(float elapsed) override;                                  // 0x14024fe10
    void vf11(Eva::EmDrawContext* ctx) override {}                      // 0x14001f580

    void SpawnHitEffects(Vfx::IVfxOwner* owner,
                         Eva::EmVector pos,
                         const Eva::EmVector& up,
                         const ShenronBreakHitEffectTable* table);      // 0x14024f8f0
    void StopBreakEffect();                                             // 0x14024fb50
    void StopErodeEffect();                                             // 0x14024fba0
    void RequestBreakEffect();                                          // 0x14024fc30
    void StartErodeEffect();                                            // 0x14024fc40

private:
    __forceinline void SpawnObjectEffect(int vfxId, ShenronErodeVfxOwner* owner);

    unsigned char m_pad1d8[8];               // +0x1d8..+0x1df
    ShenronErodeBreakObject* m_object1e0;    // +0x1e0
    ShenronErodeVfxOwner* m_vfxOwner1e8;     // +0x1e8 (vfx 0xd2)
    ShenronErodeVfxOwner* m_vfxOwner1f0;     // +0x1f0 (vfx 0xd4)
    ShenronErodeVfxOwner* m_vfxOwner1f8;     // +0x1f8 (vfx 0xd8)
    int m_erodeStarting200;                  // +0x200
    float m_erodeDelay204;                   // +0x204 (148.0f / nominal fps)
    int m_erodeLooping208;                   // +0x208
    int m_breakRequested20c;                 // +0x20c
    float m_breakDelay210;                   // +0x210 (42.0f / nominal fps)
    unsigned char m_pad214[0x0c];            // +0x214..+0x21f (observed new size 0x220 in ShenronErodeBreakObject)
};
static_assert(sizeof(ShenronErodeBreakEffect) == 0x220, "ShenronErodeBreakEffect size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
