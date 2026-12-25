#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Seven-row text/value list of the TTL menus (COMMON_TTL_MENU.iggy). RTTI
// names Menu::OggyBaseSe as the only parent. Own virtuals: ??_G and vf17;
// vf09 is folded with LevelUp::vf09 (0x14055ce00). GUESS: method names.
class TtlCmnList : public OggyBaseSe {
public:
    explicit TtlCmnList(int capacity);  // 0x1408cbee0
    ~TtlCmnList() override {}           // inlined in ??_G 0x1408cc020
    void vf09(float elapsed) override {
        if (m_ui40 == nullptr) {
            if (OggyBase::vf07()) {
                OggyBase::vf08(1, -1, -1);
            }
        } else {
            OggyBase::vf09(elapsed);
        }
    }
    void vf17(const OggyEventPrefix* event) override;  // 0x1408cc120

    void AddItem(const std::wstring& text, int value);  // 0x1408cc090
    void PlayInAnim();                                  // 0x1408cc260
    void PlayOutAnim();                                 // 0x1408cc2b0
    // mode 0 shows the scroll marker only for more than seven rows, 1 always,
    // 2 never; other modes leave UI slot 0x12 unchanged.
    void Refresh(int top, int cursor, int mode, int flag);  // 0x1408cc300

private:
    std::vector<std::wstring> m_texts1f0;  // UI slots 3..9
    std::vector<int> m_values208;          // UI slots 10..16
    int m_top220;                          // first visible row, -1 initially
    int m_cursor224;                       // cursor row, -1 initially
};
}}}  // namespace XG::Game::Menu
