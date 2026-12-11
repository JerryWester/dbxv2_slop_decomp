#pragma once
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
void sub_1404e9480(CmnDialog* dialog);  // GUESS: invokes the dialog movie's CallQuitMenu

// Lobby "thank the player who helped you" prompt. RTTI names Menu::OggyBase
// as the only parent; lobby owners allocate 0x200 bytes and construct it.
// It owns no movie of its own: a member-function-pointer state machine
// drives two CmnDialog popups (ask, then the reward notice).
// GUESS: method and member names.
class ThankYouMenu : public OggyBase {
public:
    ThankYouMenu();                                  // 0x1405f9b90
    ~ThankYouMenu() override {                       // inlined in ??_G 0x1405f9bf0
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        m_state = nullptr;
    }
    void vf09(float elapsed) override;               // 0x1405f9ca0
    // Slot 11 is ICF-folded into an identical dialog forward at 0x1405027c0
    // (inside EditCostume's code block).
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_dialog != nullptr) {
            m_dialog->vf11(ctx);
        }
    }

    void Quit();                                     // 0x1405f9c80

private:
    void CallQuitMenu() {
        if (m_dialog != nullptr) {
            sub_1404e9480(m_dialog);
        }
    }
    int StateInit();      // 0x1405f9d70
    int StateAsk();       // 0x1405f9ea0
    int StateWait();      // 0x1405f9e30
    int StateFinish();    // 0x1405f9d00

    unsigned char m_unknown1d8[8];
    CmnDialog* m_dialog;                 // +0x1e0
    int (ThankYouMenu::*m_state)();      // +0x1e8: 16-byte pointer to member (MI class)
    int m_result;                        // +0x1f8: dialog OK result, reported in input mask 4
    int m_quit;                          // +0x1fc: set by Quit
};
static_assert(sizeof(ThankYouMenu) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
