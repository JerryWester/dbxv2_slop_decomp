#pragma once
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
// Store message dialog (data/msg/menu_stp). RTTI names CmnDialog as the direct
// base; owners allocate 0x3c0 bytes. GUESS: method and member names.
class StpDialog : public CmnDialog {
public:
    StpDialog();                                  // 0x1405f31c0
    ~StpDialog() override;
    void vf09(float elapsed) override;            // 0x1405f3300

    void RequestClose();                          // 0x14057fa80, folded
    int IsClosed();                               // 0x1405f3280
    void Open(int message, int arg1, int arg2);   // 0x1405f3290

private:
    int m_message;          // +0x3a0, message table index, 1..0x15
    int m_open_requested;   // +0x3a4
    int m_unknown3a8;       // +0x3a8
    int m_close_requested;  // +0x3ac
    int m_unknown3b0;       // +0x3b0, second Open argument
    int m_unknown3b4;       // +0x3b4, third Open argument
    int m_closed;           // +0x3b8
};
static_assert(sizeof(StpDialog) == 0x3c0, "observed dialog allocation");
}}}  // namespace XG::Game::Menu
