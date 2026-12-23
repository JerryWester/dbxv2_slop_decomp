#pragma once
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Vfx {
class Object;
}
namespace Lobby {

class CharaPet;

// Places the effects that hang on the model of a pet (the vehicle or animal of a lobby character):
// nodes come from that model, direction and speed from the character.
// RTTI: XG::Game::Lobby::PetEffectVfxOwner, vtable 0x14109ecb0; member of CharaPet at +0x3c0.
class PetEffectVfxOwner : public Vfx::IVfxOwner {
public:
    int vf00(void* name) override;                                        // 0x1404ae710
    void GetMatrix(Eva::EmMatrix& out) const override;                    // 0x1404ae040
    void vf02(void* out, unsigned int node) override;                     // 0x1404ae410
    void vf03(void* out, unsigned int node) override;                     // 0x1404ae420
    int vf04() const override;                                            // 0x1404ae6f0
    ~PetEffectVfxOwner() override {}                                      // 0x14049a9b0
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;  // 0x1404ae390
    void vf08(void* out, unsigned int node) override;                     // 0x1404ae460
    void vf09(void* out, unsigned int node) override;                     // 0x1404ae3d0
    void vf10(Eva::EmVector& out) override;                               // 0x1404ae0b0
    void vf11(Eva::EmVector& out) override;                               // 0x1404ae5e0
    Vfx::EffectSfix32 GetMotionStep() override;                           // 0x1404ae560
    int vf14() override;                                                  // 0x1404ae370
    void vf15(Eva::EmVector& out) override;                               // 0x1404ae500
    void vf16(Eva::EmVector& out, int node) override;                               // 0x1404ae4a0
    void* vf17() override;                                                // 0x1404ae080
    int IsVisible() override;                                             // 0x1404ae630

    int FindModel();  // 0x1404ae750 (GUESS: name) looks the model up again; 0: there is none

private:
    friend class CharaPet;

    CharaPet* m_pet;        // +0x08
    Vfx::Object* m_object;  // +0x10 the model
};

static_assert(sizeof(PetEffectVfxOwner) == 0x18, "PetEffectVfxOwner size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
