#include "Game/Common/CharaIk.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Common {

static_assert(sizeof(CharaIk) == 0x10, "size of Mob's allocation");

CharaIk::CharaIk() : m_unk00(1), m_unk04(0), m_holder08(nullptr) {}

CharaIk::~CharaIk() {
    if (m_holder08 != nullptr) {
        delete m_holder08;
        m_holder08 = nullptr;
    }
}

void CharaIk::Setup(IChara* chara, int kind) {
    m_unk00 = 1;
    if (m_holder08 != nullptr) {
        delete m_holder08;
        m_holder08 = nullptr;
    }
    m_holder08 = new (nullptr, -1, nullptr) CharaIkHolder;
    m_holder08->Setup(chara);
    if (kind == 1) m_holder08->m_body00->UseCollision1E();
    Restart();
}

void CharaIk::Restart() {
    if (m_holder08 != nullptr) m_holder08->m_body00->m_restart254 = 1;
}

void CharaIk::SetDisabled(int disabled) {
    if (m_holder08 != nullptr && m_holder08->m_body00 != nullptr) m_holder08->m_body00->m_disabled04 = disabled;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
