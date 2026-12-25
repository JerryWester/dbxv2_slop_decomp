#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Seven-row selection list that the menus share; TtlCmnList is the one of the
// TTL menus. RTTI names Menu::OggyBaseSe as the only parent. Own virtuals: ??_G
// and vf17; vf09 is folded with 0x14055ce00. GUESS: method names.
class CmnList : public OggyBaseSe {
public:
    explicit CmnList(int capacity);                    // 0x14065fc20
    ~CmnList() override {}                             // inlined in ??_G 0x14065fd90
    void vf09(float elapsed) override {
        if (m_ui40 == nullptr) {
            if (OggyBase::vf07()) {
                OggyBase::vf08(1, -1, -1);
            }
        } else {
            OggyBase::vf09(elapsed);
        }
    }
    void vf17(const OggyEventPrefix* event) override;  // 0x14065feb0

    void AddItem(const std::wstring& text, int value, int mark);  // 0x14065fe00
    // mode 0 shows the scroll marker only for more than seven rows, 1 always,
    // 2 never; other modes leave UI slot 0x19 unchanged.
    void Refresh(int top, int cursor, int mode, int flag);  // 0x140660060

private:
    enum { kRowCount = 7 };

    std::vector<std::wstring> m_texts1f0;  // UI slots 3..9
    std::vector<int> m_values208;          // UI slots 10..16, 1 for an empty row
    std::vector<int> m_marks220;           // UI slots 17..23
    int m_top238;                          // first visible row, -1 initially
    int m_cursor23c;                       // cursor row, -1 initially
};
static_assert(sizeof(CmnList) == 0x240, "MenuOption::vf18 allocation size");
}}}  // namespace XG::Game::Menu
