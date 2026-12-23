#pragma once
#include "Game/Vfx/IVfxOwner.h"

namespace XG { namespace Game { namespace Battle {

// Minimum caller-ABI view: own vptr + opaque context pointer read at +8.
// Original allocation size, context nominal type and ownership are unrecovered.
// Slots 2/3/8/9 use the shared opaque-output/unsigned-node caller view (#1240).
// Definitions recover node composition/position and rotation queries (#1242);
// original nominal output types and alignment contracts remain unresolved.
class ItemDbVfxOwner : public Vfx::IVfxOwner {
public:
    int vf00(void* arg) override;
    void GetMatrix(Eva::EmMatrix& out) const override;
    void vf02(void* out, unsigned int node) override;
    void vf03(void* out, unsigned int node) override;
    int vf04() const override;
    ~ItemDbVfxOwner() override; // empty derived body; base lifetime remains external
    int vf06(void* arg) override;
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;
    void vf08(void* out, unsigned int node) override;
    void vf09(void* out, unsigned int node) override;
    // C212 shared physical implementations remain external/unowned/unread.
    inline void vf10(Eva::EmVector& out) override;
    inline void vf11(Eva::EmVector& out) override;
    inline Vfx::EffectSfix32 GetMotionStep() override;
    int vf14() override;
    inline void vf15(Eva::EmVector& out) override;
    inline void vf16(Eva::EmVector& out, int node) override;
    void* vf17() override;
    int IsVisible() override;
    // Slots12/19..21 inherit current IVfxOwner declarations/defaults.
    // Native base pure/source-default and original API gaps remain explicit.
private:
    void* m_context08;
};
static_assert(sizeof(ItemDbVfxOwner) == 0x10, "minimum source caller view; not allocation proof");

}}}
