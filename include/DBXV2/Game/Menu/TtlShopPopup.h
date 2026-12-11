#pragma once
#include "Game/Menu/ShopPopup.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Shop popup of the TTL (figure) title menus. RTTI names Menu::ShopPopup as
// the only parent. Own table entries: ??_G and the three item-query slots
// 18..20, while slots 1..17 stay inherited. GUESS: method and field names.
class TtlShopPopup : public ShopPopup {
public:
    explicit TtlShopPopup(void* source);                       // 0x1408bf6a0
    ~TtlShopPopup() override {}                                // inlined in ??_G 0x1408bf6e0
    void Show(int first, int second, int third, int fourth);  // 0x1408bf730
    std::wstring vf18(int index) override;                    // 0x1408bf7b0
    const wchar_t* vf19(int category, int item) override;     // 0x1408bf940
    int vf20(int category, int item, int argument) override;  // 0x1408bf990

private:
    void* m_source2c0;  // borrowed item-name source of the owning shop menu
};
}}}  // namespace XG::Game::Menu
