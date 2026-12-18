#include "Game/Battle/ShenronActionHolder.h"

namespace XG {
namespace Game {
namespace Battle {

ShenronActionHolder::ShenronActionHolder(signed char type, const ShenronActionParam* param)
    : m_action00(nullptr) {
    ShenronActionFactory factory;
    m_action00 = factory.Create(type, param);
}

ShenronActionHolder::~ShenronActionHolder() {
    if (m_action00 != nullptr) {
        delete m_action00;
        m_action00 = nullptr;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
