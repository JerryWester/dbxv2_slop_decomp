#pragma once
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
// Store message dialog (data/msg/menu_stp). RTTI names CmnDialog as the direct
// base; owners allocate 0x3c0 bytes. Open only records the message; vf09 opens
// the dialog once the movie is ready. GUESS: method and member names.
class StpDialog : public CmnDialog {
public:
    StpDialog();                                  // 0x1405f31c0
    ~StpDialog() override;                        // inlined in ??_G 0x1405f3230
    void vf09(float elapsed) override;            // 0x1405f3300

    void RequestClose();                          // 0x14057fa80, folded
    int IsClosed();                               // 0x1405f3280
    // number is printed into the message when positive. A nonzero delayed_close
    // keeps a closing dialog open until it has been shown for a second.
    void Open(int message, int number, int delayed_close);  // 0x1405f3290

private:
    int m_message;          // +0x3a0, message table index, 1..0x15
    int m_open_requested;   // +0x3a4
    int m_timeout_enabled;  // +0x3a8
    int m_close_requested;  // +0x3ac
    int m_number;           // +0x3b0
    int m_delayed_close;    // +0x3b4
    int m_closed;           // +0x3b8
};
static_assert(sizeof(StpDialog) == 0x3c0, "observed dialog allocation");
}}}  // namespace XG::Game::Menu
