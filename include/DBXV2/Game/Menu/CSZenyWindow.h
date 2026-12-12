#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
class LawDialog;

// Window with the player's currency balances (ZENY.iggy). RTTI names
// Menu::OggyBase, not OggyBaseSe, as the direct base. Owners allocate 0x250
// bytes. It shows two balances, picked at construction. GUESS: method and
// member names.
class CSZenyWindow : public OggyBase {
public:
    CSZenyWindow(int show_on_load, int first_kind, int second_kind);  // 0x14062c260
    ~CSZenyWindow() override;                          // inlined in ??_G 0x14062c370
    void vf09(float elapsed) override;                 // 0x14062c6f0
    void vf11(Eva::EmDrawContext* ctx) override;       // 0x14062c440
    void vf12() override;                              // 0x14062c480
    void vf13(const OggyEventPrefix* event) override;  // 0x14062c400, folded with an identical slot
    void vf17(const OggyEventPrefix* event) override;  // 0x14062c420

    int IsLawDialogOpen() const;                       // 0x14062c490
    int Show();                                        // 0x14062c4a0
    int UpdateAmounts();                               // 0x14062c9f0

private:
    enum State {
        kStateLoading = 0,
        kStateReady = 1,
        kStateShown = 2,
        kStateClosing = 3,
        kStateLawDialog = 4,
    };

    int UpdateAmountsImpl();
    int ShowImpl();
    void UpdateButtonGuide();                          // 0x14062c5a0
    void OnEvent(int type, int value);                 // 0x14062cab0

    unsigned char m_unknown1d8[8];
    int m_state;                     // +0x1e0
    int m_kinds[2];                  // +0x1e4: currency of each row (see UpdateAmountsImpl)
    int m_show_on_load;              // +0x1ec
    int m_close_requested;           // +0x1f0, set by vf12
    LawDialog* m_law_dialog;         // +0x1f8
    std::wstring m_text200;          // +0x200: UI text slot 6, a single space
    std::wstring m_button_guide;     // +0x220: UI text slot 5
    std::uintptr_t m_refresh_guide;  // +0x240: the movie's RefreshButtonGuide
    unsigned char m_unknown248[8];
};
static_assert(sizeof(CSZenyWindow) == 0x250, "observed window allocation");
}}}  // namespace XG::Game::Menu
