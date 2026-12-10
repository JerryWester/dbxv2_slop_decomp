#include "Game/Menu/Result.h"

namespace XG {
namespace Game {
namespace Menu {

// Releases one owned child and clears the slot, in the order the original
// destructor uses (not declaration order).
#define RESULT_RELEASE(p) \
    if ((p) != nullptr) { \
        delete (p);       \
        (p) = nullptr;    \
    }

Result::~Result() {
    RESULT_RELEASE(m_child1500);
    RESULT_RELEASE(m_child1508);
    RESULT_RELEASE(m_child1510);
    RESULT_RELEASE(m_child1518);
    RESULT_RELEASE(m_child1520);
    RESULT_RELEASE(m_child1540);
    RESULT_RELEASE(m_child1528);
    RESULT_RELEASE(m_child1530);
    RESULT_RELEASE(m_child1578);
    RESULT_RELEASE(m_child1548);
    RESULT_RELEASE(m_child1538);
    RESULT_RELEASE(m_child1550);
    RESULT_RELEASE(m_child1558);
    RESULT_RELEASE(m_child1560);
    RESULT_RELEASE(m_child1568);
    RESULT_RELEASE(m_child1570);
}

#undef RESULT_RELEASE

}  // namespace Menu
}  // namespace Game
}  // namespace XG
