#include "Game/Menu/OdekakeResult.h"

namespace XG {
namespace Game {
namespace Menu {

OdekakeResult::~OdekakeResult() {
    if (m_obj200 != nullptr) {
        delete m_obj200;
        m_obj200 = nullptr;
    }
    if (m_obj878 != nullptr) {
        delete m_obj878;
        m_obj878 = nullptr;
    }
    if (m_obj880 != nullptr) {
        delete m_obj880;
        m_obj880 = nullptr;
    }
    if (m_sub870 != nullptr) {
        delete m_sub870;
        m_sub870 = nullptr;
    }

    vf03();
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
