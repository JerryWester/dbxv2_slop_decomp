#include "XG/Heap.h"
#include "Game/Menu/PartnerCustomizeStatus.h"
#include "Game/Menu/LoginBonus.h"

// The original array callback is the shared out-of-line string destructor.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG { namespace Game { namespace Menu {
void sub_14066d620(OggyBase* self, const char* path, int flags);

PartnerCustomizeStatus::PartnerCustomizeStatus(int value, void* borrowed, int option)
    : OggyBaseSe(0, 0),
      m_child238(nullptr),
      m_child240(nullptr),
      m_child248(nullptr),
      m_value250(value),
      m_borrowed258(borrowed),
      m_value260(option),
      m_text268(nullptr) {
    Common::OggyBase::vf03();
    sub_14066d620(this, "data/msg/customize_status_text", 1);
    OggyBase::vf05();
    m_text268 = new (nullptr, -1, nullptr) LoginBonusTextState(0x20, 4, 1.0f, 0);
    SetState(&PartnerCustomizeStatus::StateIdle);
}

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
