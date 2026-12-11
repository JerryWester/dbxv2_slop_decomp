#pragma once
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
// Logout/disconnect confirmation (data/msg/logout_text). RTTI names
// Menu::OggyBase as the only parent; lobby owners allocate 0x1f0 bytes and
// construct it with a message type 0..3. GUESS: method and member names.
class LogoutDialog : public OggyBase {
public:
    explicit LogoutDialog(int type);                 // 0x14057f660
    ~LogoutDialog() override {                       // inlined in ??_G 0x14057f6d0
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
    }
    void vf09(float elapsed) override;               // 0x14057f780
    void vf11(Eva::EmDrawContext* ctx) override;     // 0x14057f760

    void CallQuitMenu();                             // 0x14057f740

    unsigned char m_unknown1d8[8];
    int m_type;            // +0x1e0: index into the message key/mode tables
    CmnDialog* m_dialog;   // +0x1e8: created by vf09 once the movie is ready
};
static_assert(sizeof(LogoutDialog) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
