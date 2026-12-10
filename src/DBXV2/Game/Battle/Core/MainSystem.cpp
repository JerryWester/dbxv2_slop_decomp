#include "Game/Battle/Core/MainSystem.h"

namespace XG {
namespace Game {
namespace Battle {
namespace Core {

extern int g_141580ca4;
extern void sub_140154140(MainSystem* self);

MainSystem::~MainSystem() {
    g_141580ca4 = 0;
    m_flags24 &= ~2u;
    sub_140154140(this);
    if (m_owned28 != nullptr) {
        delete m_owned28;
        m_owned28 = nullptr;
    }
}

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
