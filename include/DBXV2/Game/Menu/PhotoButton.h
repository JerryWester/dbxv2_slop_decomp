#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// Button guide of the photo menus. RTTI names Menu::OggyBase as the only
// parent. Only the interface that PhotoFilter uses; size and members are open.
class PhotoButton : public OggyBase {
public:
    PhotoButton();
    ~PhotoButton() override;                              // ??_G 0x1407a3330
    void vf09(float elapsed) override;                    // 0x1407a33c0
    void vf16(const OggyEventPrefix* event) override {}
    void vf17(const OggyEventPrefix* event) override {}

    void sub_1407a33a0(int buttons);                      // GUESS: guide entries to show
};
}}}  // namespace XG::Game::Menu
