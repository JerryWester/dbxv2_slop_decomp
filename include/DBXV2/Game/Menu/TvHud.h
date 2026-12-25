#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Movie with the button guide of the television in the lobby. RTTI names
// OggyBaseSe as the only parent. vf11 and vf13 are folded with 0x140462950 and
// 0x1404c3ac0. GUESS: method and member names.
class TvHud : public OggyBaseSe {
public:
    TvHud();                                           // 0x140615410
    ~TvHud() override;                                 // inlined in ??_G 0x140615510
    void vf09(float elapsed) override;                 // 0x140615620
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix*) override {
        SetMenuFlagMask(2, 1);
        SetMenuFlagMask(1, 1);
    }
    void vf14(const OggyEventPrefix*) override {}
    void vf17(const OggyEventPrefix* event) override;  // 0x140615570

    void Close();  // 0x1406155b0
    void Open();   // 0x1406155e0
    int IsReady() const { return m_is_ready1f0; }
    int GetShownMode() const { return m_shown_mode218; }

private:
    enum State { kStateNone = -1, kStateOpening = 0, kStateOpened = 1, kStateClosing = 2, kStateClosed = 3 };

    int m_is_ready1f0;        // the movie runs
    int m_state1f4;           // State
    std::wstring m_guide1f8;
    int m_shown_mode218;      // mode of the text in the movie, -1 initially
    int m_mode21c;            // 1 = with the entry NAV_SIG_00_059_QLOC
};
static_assert(sizeof(TvHud) == 0x220, "end of the members");
}}}  // namespace XG::Game::Menu
