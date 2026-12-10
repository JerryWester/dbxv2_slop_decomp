#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// RTTI identifies Menu::OggyBase as the primary parent. Only the required
// prefix is known; the eight bytes before the draw-enable state and the
// trailing bytes retain their opaque representation.
class LobbyMenuBg : public OggyBase {
public:
    LobbyMenuBg();
    ~LobbyMenuBg() override {}
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override; // Shared external body.
    // GUESS: method names, from the actual end/start label arguments.
    void PlayEnd();
    void PlayLabel(const char* label);
private:
    unsigned char m_unknown1d8[8];
    int m_draw_enabled1e0;
    unsigned char m_unknown1e4[0x0c];
};
static_assert(sizeof(LobbyMenuBg) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
