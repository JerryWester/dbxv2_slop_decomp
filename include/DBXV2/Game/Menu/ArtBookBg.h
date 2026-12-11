#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// Animated background of the digital art book menu (ARTBOOK_BG.iggy).
// RTTI 0x141267928 names Menu::OggyBase as the only parent; DArtBookMenu
// allocates 0x1f0 bytes. Slot 11 (0x1404c2060, draw only while m_shown1e0 is
// set) and the two small helpers 0x1404c2070 (close) and 0x1404c20a0 (set
// m_shown1e0) are ICF-shared with LobbyMenuBg and stay external.
// GUESS: method and member names.
class ArtBookBg : public OggyBase {
public:
    ArtBookBg();                                    // 0x1404c1f60
    ~ArtBookBg() override {}                        // inlined in ??_G 0x1404c2010
    void vf09(float elapsed) override;              // 0x1404c20b0
    void vf11(Eva::EmDrawContext* context) override;  // shared external body

private:
    // Inlined into vf09 with the "start" label.
    void PlayLabel(const char* label);

public:
    unsigned char m_unknown1d8[8];
    int m_shown1e0;  // +0x1e0, set once the movie is created
    unsigned char m_unknown1e4[0x0c];
};
static_assert(sizeof(ArtBookBg) == 0x1f0, "observed ArtBookBg allocation");
}}}  // namespace XG::Game::Menu
