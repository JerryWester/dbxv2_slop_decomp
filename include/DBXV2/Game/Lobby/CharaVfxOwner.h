#pragma once
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

// Gives the effects of a lobby character its model, its direction and its speed. Two of them are
// members of ILobbyChara (+0x5c8 and +0x5e0).
// RTTI: XG::Game::Lobby::CharaVfxOwner, vtable 0x14109d688; most slots are shared with PetVfxOwner.
class CharaVfxOwner : public Vfx::IVfxOwner {
public:
    int vf00(void* name) override;                                        // 0x1404a6130
    void GetMatrix(Eva::EmMatrix& out) const override;                    // 0x1404a5cc0
    void vf02(void* out, unsigned int node) override;                     // 0x1404a5e50
    void vf03(void* out, unsigned int node) override;                     // 0x1404a5ee0
    int vf04() const override;                                            // 0x14024b8d0 (shared body)
    ~CharaVfxOwner() override {}                                          // 0x140485db0
    int vf06(void* arg) override;                                         // 0x1404a5d70
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;  // 0x1404a5da0
    void vf08(void* out, unsigned int node) override;                     // 0x1404a5f00
    void vf09(void* out, unsigned int node) override;                     // 0x1404a5df0
    void vf10(Eva::EmVector& out) override;                               // 0x1404a5d10
    void vf11(Eva::EmVector& out) override;                               // 0x1404a6020
    Vfx::EffectSfix32 GetMotionStep() override;                           // 0x1404a5fb0
    int vf14() override;                                                  // 0x1404a5d50
    void vf15(Eva::EmVector& out) override;                               // 0x1404a5f60
    void vf16(Eva::EmVector& out, int node) override;                               // 0x1404a5f20
    void* vf17() override;                                                // 0x1404a5ce0
    int IsVisible() override;                                             // 0x1404a6060

private:
    ILobbyChara* m_chara;  // +0x08
    int m_unk10;           // +0x10 not 0: the effects are hidden together with the character
};

static_assert(sizeof(CharaVfxOwner) == 0x18, "CharaVfxOwner size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
