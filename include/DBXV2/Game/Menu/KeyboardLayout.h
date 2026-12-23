#pragma once

namespace XG { namespace Game {
namespace Common { struct OggyUiPrefix; }
namespace Menu {

// Tells the kind of the keyboard for the key icons. 0x140698980 returns the only object; its
// members are not known. GUESS: all names.
class KeyboardLayout {
public:
    enum { kKind6 = 6 };  // layouts whose name ends in 15 at the seventh place

    int GetKind();                                            // 0x140698b10
    // Sends the kind of the pad or keyboard and its buttons to a movie. *kind is asked for
    // once, while it is negative.
    void UpdateIcons(Common::OggyUiPrefix* ui, int* kind);    // 0x140698b90
};
}}}  // namespace XG::Game::Menu
