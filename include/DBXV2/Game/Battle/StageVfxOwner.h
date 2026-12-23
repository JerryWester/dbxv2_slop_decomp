#pragma once
#include "Game/Vfx/IVfxOwner.h"

namespace XG { namespace Game { namespace Battle {

// Minimum caller view only: own vptr and context pointer at +8. Original
// allocation, context nominal type, ownership and constructor remain unknown.
// Names/types/constness inherit the existing IVfxOwner caller ABI, not a
// recovered original API. Slots2/3/8/9 retain opaque outputs (#1240).
class StageVfxOwner : public Vfx::IVfxOwner {
public:
    int vf00(void* arg) override;
    void GetMatrix(Eva::EmMatrix& out) const override;
    void vf02(void* out, unsigned int node) override;
    void vf03(void* out, unsigned int node) override;
    int vf04() const override;
    ~StageVfxOwner() override; // C215 auxiliary ordinary body, no native address/credit
    int vf06(void* arg) override;
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;
    void vf08(void* out, unsigned int node) override;
    void vf09(void* out, unsigned int node) override;
    // Common native targets stay external/unread; no body equivalence implied.
    void vf10(Eva::EmVector& out) override;
    void vf11(Eva::EmVector& out) override;
    // C212 folded implementations: inline declarations only, no body/credit.
    inline Vfx::EffectSfix32 GetMotionStep() override;
    int vf14() override;
    inline void vf15(Eva::EmVector& out) override;
    inline void vf16(Eva::EmVector& out, int node) override;
    void* vf17() override;
    int IsVisible() override;
    // Slots12/19..21 retain the current inherited defaults and their unresolved
    // native/source contracts, including IVfxOwner's native-pure/default gap.
private:
    void* m_context08;
};
static_assert(sizeof(StageVfxOwner) == 0x10, "minimum caller view, not allocation proof");

}}}
