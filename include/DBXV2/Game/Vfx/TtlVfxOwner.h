#pragma once
#include "Eva/EmMath.h"
#include "Game/Vfx/IVfxOwner.h"

namespace XG {
namespace Game {
namespace Vfx {

float CalcAngleXZ(const Eva::EmVector& a, const Eva::EmVector& b);

class TtlVfxOwner : public IVfxOwner {
public:
    TtlVfxOwner();
    virtual ~TtlVfxOwner();

    void Update();

    int vf00(void* arg) override;
    void GetMatrix(Eva::EmMatrix& out) const override;
    void vf02(void* out, unsigned int node) override;
    void vf03(void* out, unsigned int node) override;
    int vf04() const override { return 1; }
    int vf06(void* arg) override;
    void GetNodeLocalPosition(Eva::EmVector& out, unsigned int node) override;
    void vf08(void* out, unsigned int node) override {}
    void vf09(void* out, unsigned int node) override {}
    void vf10(Eva::EmVector& out) override;
    void vf11(Eva::EmVector& out) override;
    EffectSfix32 GetMotionStep() override;
    int vf14() override { return 0; }
    void vf15(Eva::EmVector& out) override { out = m_scale; }
    void vf16(Eva::EmVector& out, int node) override;  // 0x140196e20 (shared body), not read
    void* vf17() override;
    int IsVisible() override;
    int IsMotionSyncEnabled() override { return m_motion_sync; }
    short GetMotionStartFrame() override;
    short GetMotionMaxFrame() override;

    void SetMotionFrames(short start_frame, short max_frame);
    void SetPosition(float x, float y, float z);
    void SetRotation(float x, float y, float z);
    void SetScale(float x, float y, float z);

    // Out-of-line (ICF-folded) accessors called by TtlVfxUtil.
    void SetPosition(const Eva::EmVector& position);  // folded: 0x140431bd0
    Eva::EmVector GetPosition() const;
    void SetFlag0C();
    void SetVisible(int visible);
    void SetReverse(int reverse);
    void SetCharaIndex(int chara_index);
    void SetMotionSync(int enable);
    void SetRotationY(float y);

    int m_chara_index;        // 0x08
    int m_unk0c;              // 0x0c
    Eva::EmVector m_position; // 0x10
    Eva::EmVector m_rotation; // 0x20
    Eva::EmVector m_scale;    // 0x30
    Eva::EmMatrix m_matrix;   // 0x40
    int m_visible;            // 0x80
    int m_reverse;            // 0x84
    int m_motion_sync;        // 0x88
    short m_start_frame;      // 0x8c
    short m_max_frame;        // 0x8e
};

static_assert(sizeof(TtlVfxOwner) == 0x90, "TtlVfxOwner size");

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
