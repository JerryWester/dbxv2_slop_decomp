#include "Game/Quest/Attach/AttachPowerUp.h"
#include "Game/Quest/Attach/AttachChara.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

AttachPowerUp::AttachPowerUp() : m_seconds08(0.0f), m_timer0c(0.0f) {
}

void AttachPowerUp::vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) {
    if (param != nullptr && owner != nullptr) {
        m_seconds08 = static_cast<float>(param->m_seconds28);
        m_timer0c = 0.0f;
    }
}

int AttachPowerUp::vf04(AttachChara* chara) {
    return (chara->m_flags2f8 >> 17) & 1;
}

void AttachPowerUp::vf02(AttachChara* chara, float delta) {
    if (chara == nullptr) {
        return;
    }
    if ((chara->m_flags2f8 & 2) == 0) {
        return;
    }
    m_timer0c += delta;
    if (m_timer0c > m_seconds08 * 60.0f) {
        m_timer0c = 0.0f;
        chara->m_flags2f8 |= 0x20000;
        chara->SetState(1, 1);
        chara->PlayEffect(0xb, 0, 0);
        chara->SetSubState(-1);
    }
}

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
