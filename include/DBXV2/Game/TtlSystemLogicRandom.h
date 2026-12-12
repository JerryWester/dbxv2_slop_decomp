#pragma once
#include "XG/Singleton.h"
#include "Eva/EmRandom.h"

namespace XG {
namespace Game {

class TtlSystemLogicRandom : public Singleton<TtlSystemLogicRandom> {
public:
    TtlSystemLogicRandom();

    float GetFlt() const;
    unsigned int GetInt() const;
    unsigned int GetSeed() const;
    void SetSeed(unsigned int seed);

    Eva::EmRandom m_random;  // 0x08..0x18
};

static_assert(sizeof(TtlSystemLogicRandom) == 0x18, "TtlSystemLogicRandom size");

}  // namespace Game
}  // namespace XG
