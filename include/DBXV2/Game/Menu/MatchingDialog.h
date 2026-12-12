#pragma once
#include "Game/Menu/CmnDialog.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Online matching message dialog (data/msg/menu_matching_text). RTTI names
// CmnDialog as the direct base; owners allocate 0x420 bytes. Open only records
// the message; vf09 opens the dialog once the movie is ready. GUESS: method and
// member names. Event/BattleNormal.h still has a separate opaque view of this
// class; do not include both.
class MatchingDialog : public CmnDialog {
public:
    MatchingDialog();                           // 0x14057f9a0
    ~MatchingDialog() override;                 // inlined in ??_G 0x14057fa20
    void vf09(float elapsed) override;          // 0x14057fbf0

    void RequestClose();                        // 0x14057fa80, folded with StpDialog
    // Text printed into the next message when it has no name; null or empty
    // releases it.
    void SetText(const wchar_t* text);          // 0x14057fa90
    // name is printed into the message when not empty. A nonzero delayed_close
    // keeps a closing dialog open until it has been shown for a second.
    void Open(int message, const char* name, int delayed_close);  // 0x14057fb70
    int IsCloseRequested();                     // 0x14057fef0
    int GetMessageValue04();                    // 0x14057ff00

private:
    int m_message;             // +0x3a0, message table index, 0..0x57
    int m_open_requested;      // +0x3a4
    int m_timeout_enabled;     // +0x3a8
    int m_close_requested;     // +0x3ac
    char m_name[0x40];         // +0x3b0, UTF-8
    int m_delayed_close;       // +0x3f0
    std::wstring m_text;       // +0x3f8
    // Never accessed here; may only be alignment padding of the object.
    unsigned char m_unknown418[8];
};
static_assert(sizeof(MatchingDialog) == 0x420, "observed dialog allocation");
}}}  // namespace XG::Game::Menu
