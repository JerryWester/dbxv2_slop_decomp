#include "XG/Heap.h"
#include "Game/Menu/PartnerCustomizeStatus.h"
#include "Game/Menu/LoginBonus.h"

// The original array callback is the shared out-of-line string destructor.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {
PartnerCustomizeStatus::~PartnerCustomizeStatus() {
    if (m_text268 != nullptr) {
        delete m_text268;
        m_text268 = nullptr;
    }
    if (m_child248 != nullptr) {
        delete m_child248;
        m_child248 = nullptr;
    }
    if (m_child240 != nullptr) {
        delete m_child240;
        m_child240 = nullptr;
    }
    if (m_child238 != nullptr) {
        delete m_child238;
        m_child238 = nullptr;
    }
    Common::OggyBase::vf04();
}
}}}  // namespace XG::Game::Menu
