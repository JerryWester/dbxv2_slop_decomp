#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Popup of the TTL figure menus (POPUP_TTL.iggy). RTTI names Menu::OggyBaseSe
// as the only parent; vf09 is the only own virtual (slot 17 stays the
// inherited empty Menu::OggyBase::vf17). GUESS: method and field names.
class TtlMenuPopup : public OggyBaseSe {
public:
    TtlMenuPopup(int value1f0, int value1f4);  // 0x1408c0180
    ~TtlMenuPopup() override;                  // inlined in ??_G 0x1408c0280
    void vf09(float elapsed) override;         // 0x1408c02f0

private:
    int m_value1f0;          // UI slot 4; first sub_140920c80 argument
    int m_value1f4;          // UI slot 2; > 1 selects the plural heading
    std::wstring m_text1f8;  // formatted UI slot 5 text
    std::wstring m_text218;  // formatted UI slot 7 text
};
}}}  // namespace XG::Game::Menu
