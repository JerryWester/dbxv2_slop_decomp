#pragma once
#include "Game/Quest/Attach/AttachRoll.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// RTTI AttachRegenerate (vtable dat_14110c150). After the configured time
// a defeated character comes back, up to a limited number of times.
class AttachRegenerate : public AttachRoll {
public:
    AttachRegenerate();  // 0x1407cf190
    ~AttachRegenerate() override {}

    void vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) override;  // 0x1407cf210
    void vf02(AttachChara* chara, float delta) override;  // 0x1407cf2b0
    void vf03() override { m_timer10 = 0.0f; }  // ICF 0x1400bd2c0
    int vf04(AttachChara* chara) override;  // 0x1407cf240

private:
    int m_limit08;      // +0x08: most regenerations, -1 for none
    float m_seconds0c;  // +0x0c
    float m_timer10;    // +0x10, in frames
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
