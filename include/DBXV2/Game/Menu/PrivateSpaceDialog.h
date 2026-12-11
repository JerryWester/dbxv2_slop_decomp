#pragma once
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
// Private-space confirmation popup (data/msg/private_space_text). RTTI names
// Menu::OggyBase as the only parent; lobby owners allocate 0x1f0 bytes and
// construct it with a message type 0..1. Same shape as LogoutDialog.
// GUESS: method and member names.
class PrivateSpaceDialog : public OggyBase {
public:
    explicit PrivateSpaceDialog(int type);           // 0x1405962f0
    ~PrivateSpaceDialog() override {                 // inlined in ??_G 0x140596360
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
    }
    void vf09(float elapsed) override;               // 0x1405963d0
    // Slot 11 is ICF-folded with LogoutDialog::vf11 (0x14057f760).
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_dialog != nullptr) {
            m_dialog->vf11(ctx);
        }
    }

    unsigned char m_unknown1d8[8];
    int m_type;            // +0x1e0: index into the message key/mode tables
    CmnDialog* m_dialog;   // +0x1e8: created by vf09 once the movie is ready
};
static_assert(sizeof(PrivateSpaceDialog) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
