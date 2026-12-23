#pragma once
#include "Game/Vfx/IVfxOwner.h"

namespace XG { namespace Game {
namespace Common { class IChara; }
namespace Demo {

// Borrowed character view. Construction and the complete native allocation
// remain outside this scope. The Battle-folded overrides stay external.
class VfxOwner : public Vfx::IVfxOwner {
public:
    VfxOwner();
    ~VfxOwner() override;

    int vf00(void* arg) override;                                  // shared 0x14024b8e0
    void GetMatrix(Eva::EmMatrix& out) const override;              // shared 0x14024b590
    void vf02(void* out, unsigned int node) override;              // shared 0x14024b7d0
    void vf03(void* out, unsigned int node) override;              // shared 0x14024b7f0
    int vf04() const override;                                    // shared 0x14024b8d0
    int vf06(void* arg) override;                                 // folded argument return, 0x1400be0d0
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;
    void vf08(void* out, unsigned int node) override;              // shared 0x14024b810
    void vf09(void* out, unsigned int node) override;
    void vf10(Eva::EmVector& out) override;
    void vf11(Eva::EmVector& out) override;
    Vfx::EffectSfix32 GetMotionStep() override;
    int vf14() override;                                          // shared 0x14024b6f0
    void vf15(Eva::EmVector& out) override;                        // shared 0x14024b870
    void vf16(Eva::EmVector& out, int node) override;              // shared 0x14024b830
    void* vf17() override;
    int IsVisible() override { return 1; }

    Common::IChara* m_chara08;
};
static_assert(sizeof(VfxOwner) == 0x10, "borrowed-character source view only");

} } }  // namespace XG::Game::Demo
