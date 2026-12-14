#pragma once
#include "Game/Quest/Attach/AttachRoll.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// GUESS: name. The setup argument read by AttachPowerUp::vf01.
struct AttachParam {
    unsigned char m_unknown00[0x28];
    int m_seconds28;  // seconds until the power up
};

// RTTI AttachPowerUp (vtable dat_14110c0b8). Once the character's power up
// flag is set, counts frames and after the configured time powers it up.
class AttachPowerUp : public AttachRoll {
public:
    AttachPowerUp();  // 0x1407cf050
    ~AttachPowerUp() override {}

    void vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) override;  // 0x1407cf0d0
    void vf02(AttachChara* chara, float delta) override;  // 0x1407cf100
    void vf03() override { m_timer0c = 0.0f; }  // ICF 0x1400433f0
    int vf04(AttachChara* chara) override;  // 0x1407cf0f0

private:
    float m_seconds08;  // +0x08
    float m_timer0c;    // +0x0c, in frames
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
