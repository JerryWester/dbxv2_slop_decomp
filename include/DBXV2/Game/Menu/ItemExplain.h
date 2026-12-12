#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Item description panel of the shop (ITEMLIST_EXPLAIN.iggy). RTTI names
// OggyBaseSe as the only parent; own virtuals are ??_G and vf17. Menu::Shop
// constructs it and calls the members. GUESS: method, member and state names.
class ItemExplain : public OggyBaseSe {
public:
    ItemExplain();                                     // 0x14053b5d0
    ~ItemExplain() override {}                         // expanded in ??_G 0x14053b6b0
    void vf17(const OggyEventPrefix* event) override;  // 0x14053b710

    int IsShown() const;               // 0x14053b750
    int IsHidden() const;              // 0x14053b760
    void Hide();                       // 0x14053b780
    void SetText(const wchar_t* text);  // 0x14053b790

private:
    // Reported by movie event 1; only the two groups are told apart here.
    enum State { kOpening, kOpened, kClosing, kClosed };

    int m_flag1f0;        // +0x1f0, set by movie event 0
    State m_state;        // +0x1f4
    std::wstring m_text;  // +0x1f8
};
static_assert(sizeof(ItemExplain) == 0x218, "observed member range");
}}}  // namespace XG::Game::Menu
