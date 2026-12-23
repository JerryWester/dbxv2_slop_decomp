#pragma once
#include "Game/Menu/OggyBase.h"
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// Button guide of the photo menus. RTTI names Menu::OggyBase as the only
// parent. GUESS: method and member names.
class PhotoButton : public OggyBase {
public:
    PhotoButton();                                        // 0x1407a3250
    ~PhotoButton() override;                              // inlined in ??_G 0x1407a3330
    void vf09(float elapsed) override;                    // 0x1407a33c0
    void vf16(const OggyEventPrefix* event) override {}
    void vf17(const OggyEventPrefix* event) override {}

    void sub_1407a33a0(int buttons);                      // selects the guide, 0..14
    int AddButton(int button, int text);                  // 0x1407a3460, always 1
    void UpdateGuide();                                   // 0x1407a35d0

private:
    unsigned char m_unk1d8[8];  // not used here; OggyBaseSe has the same gap
    int m_is_changed1e0;
    int m_buttons1e4;
    std::wstring m_guide1e8;
};
static_assert(sizeof(PhotoButton) == 0x210, "end of the members");
}}}  // namespace XG::Game::Menu
