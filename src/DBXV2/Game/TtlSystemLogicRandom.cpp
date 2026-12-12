// XG::Game::TtlSystemLogicRandom
#include "XG/Heap.h"
#include "Game/TtlSystemLogicRandom.h"

namespace XG {
namespace Game {

TtlSystemLogicRandom::TtlSystemLogicRandom() {}

float TtlSystemLogicRandom::GetFlt() const {
    return m_random.GetFlt();
}

unsigned int TtlSystemLogicRandom::GetInt() const {
    return m_random.GetInt();
}

unsigned int TtlSystemLogicRandom::GetSeed() const {
    return m_random.GetSeed();
}

void TtlSystemLogicRandom::SetSeed(unsigned int seed) {
    m_random = Eva::EmRandom(seed);
}

}  // namespace Game
}  // namespace XG
