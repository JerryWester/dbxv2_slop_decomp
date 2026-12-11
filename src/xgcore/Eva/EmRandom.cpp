#include "Eva/EmRandom.h"
#include "XG/Heap.h"
#include <stdlib.h>

namespace XG {
namespace Eva {

EmRandom::EmRandom() : m_seed(0) {}

EmRandom::EmRandom(unsigned int seed) : m_seed(seed) {}

EmRandom::~EmRandom() {}

void EmRandom::SetSeed(unsigned int seed) { m_seed = seed; }

unsigned int EmRandom::GetInt() const {
    m_seed = _rotl(m_seed * 1664525 + 1013904223, 16);
    return m_seed;
}

// Uses the top 23 bits as the mantissa of a float in [1, 2).
float EmRandom::GetFlt() const {
    union {
        unsigned int u;
        float f;
    } bits;
    m_seed = _rotl(m_seed * 1664525 + 1013904223, 16);
    bits.u = (m_seed >> 9) | 0x3f800000;
    return bits.f - 1.0f;
}

}  // namespace Eva
}  // namespace XG
