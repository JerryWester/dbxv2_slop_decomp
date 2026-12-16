#include "Game/Battle/HudScouter/ObjectInfo.h"

namespace XG {
namespace Game {
namespace Battle {
namespace HudScouter {

ObjectInfo::ObjectInfo()
    : m_opaque38(0),
      m_opaque40(0),
      m_vector50(Eva::EmMathConst::vZero),
      m_vector90(Eva::EmMathConst::vOne),
      m_vectorA0(Eva::EmMathConst::vZero),
      m_word120(~0u),
      m_word148(1) {
    // The owned body writes these after the external member constructor.
    m_opaque08[0] = 0;
    m_opaque08[1] = 0;
    m_opaque08[2] = 0;
    m_opaque08[3] = 0;
    m_opaque08[4] = ~0ull;
    m_opaque08[5] = ~0ull;
    Eva::EmVector* vector = m_vectors60;
    std::size_t remaining = sizeof(m_vectors60) / sizeof(m_vectors60[0]);
    do {
        *vector++ = Eva::EmMathConst::vZero;
    } while (--remaining);
}

}  // namespace HudScouter
}  // namespace Battle
}  // namespace Game
}  // namespace XG
