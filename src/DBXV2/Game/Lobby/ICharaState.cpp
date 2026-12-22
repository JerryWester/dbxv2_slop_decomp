#include "XG/Heap.h"
#include "Game/Lobby/ICharaState.h"

namespace XG {
namespace Game {
namespace Lobby {

void ICharaState::vf01() {
    m_active = 1;
    m_time14 = 0.0f;
}

void ICharaState::vf02() {
    m_active = 0;
}

void ICharaState::vf04(float) {}

float ICharaState::vf05() {
    return 0.5f;
}

float ICharaState::vf06() {
    return 0.0f;
}

int CharaStateNull::vf03(float) {
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
