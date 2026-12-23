#pragma once
#include <vector>
#include "XG/Heap.h"
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Vfx {
class Object;
}
namespace Lobby {

class CharaPet;
class ILobbyChara;

// GUESS: name. One effect of the owner.
struct PetVfxLink {
    Vfx::Object* m_object;  // +0x00
    int m_type;             // +0x08 0: a model
    int m_unk0c;            // +0x0c
};

// Places the effects of a lobby character that rides. The vehicle or animal is itself an effect with
// a model; the owner keeps the matrices of that model and seats the rider at its pelvis node.
// RTTI: XG::Game::Lobby::PetVfxOwner, vtable 0x14109ebf8. The slots marked "shared" have the same
// bodies as CharaVfxOwner.
struct PetVfxLinks {
    ~PetVfxLinks();
    PetVfxLink* m_begin, *m_end, *m_cap;
    const PetVfxLink* begin() const { return m_begin; }
    const PetVfxLink* end() const { return m_end; }
};
class PetVfxOwner : public Vfx::IVfxOwner {
public:
    int vf00(void* name) override;                                        // 0x1404af780
    void GetMatrix(Eva::EmMatrix& out) const override;                    // shared
    void vf02(void* out, unsigned int node) override;                     // 0x1404ae9f0
    void vf03(void* out, unsigned int node) override;                     // shared
    int vf04() const override;                                            // shared
    ~PetVfxOwner() override {                                             // 0x14049a8e0
        if (m_nodes != nullptr) {
            delete[] m_nodes;
            m_nodes = nullptr;
        }
    }
    int vf06(void* arg) override;                                         // shared
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;  // shared
    void vf08(void* out, unsigned int node) override;                     // 0x1404aee70
    void vf09(void* out, unsigned int node) override;                     // shared
    void vf10(Eva::EmVector& out) override;                               // 0x1404ae7a0
    void vf11(Eva::EmVector& out) override;                               // shared
    void vf12(Eva::EmVector& out) override;                               // 0x1404af020
    Vfx::EffectSfix32 GetMotionStep() override;                           // shared
    int vf14() override;                                                  // shared
    void vf15(Eva::EmVector& out) override;                               // shared
    void vf16(Eva::EmVector& out, int node) override;                               // shared
    void* vf17() override;                                                // shared
    int IsVisible() override;                                             // 0x1404af6d0

    // GUESS: names.
    Vfx::Object* FindModel();                                    // 0x1404ae8c0
    void GetNodeMatrix(Eva::EmMatrix* out, int node) const;       // 0x1404ae930
    void GetNodeLocalMatrix(Eva::EmMatrix* out, int node) const;  // 0x1404ae9b0
    void UpdateNodes(const Vfx::Object* object);                  // 0x1404af7b0

private:
    friend class CharaPet;

    ILobbyChara* m_chara;              // +0x08
    unsigned char m_pad10[0x10];       // +0x10
    Eva::EmMatrix m_base;              // +0x20
    Eva::EmMatrix* m_nodes;            // +0x60
    int m_node_count;                  // +0x68
    int m_unk6c;                       // +0x6c not 0: vf08 gives the rotation of the rider's node
    PetVfxLinks m_links;   // +0x70
};

static_assert(sizeof(PetVfxOwner) == 0x90, "PetVfxOwner size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
