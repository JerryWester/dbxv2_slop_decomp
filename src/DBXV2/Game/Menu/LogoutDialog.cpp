#include "XG/Heap.h"
#include "Game/Menu/LogoutDialog.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(LogoutDialog, m_type) == 0x1e0, "logout type");
static_assert(offsetof(LogoutDialog, m_dialog) == 0x1e8, "logout dialog");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_1404e9480(CmnDialog* dialog);  // invokes the movie's CallQuitMenu

extern const wchar_t* g_logout_dialog_keys[4];  // dat_1414bc460: GNL_DLG_00_000, _00_004, _99_000, _31_000
extern const int g_logout_dialog_modes[4];      // dat_1410bfb08: 2, 1, 1, 2

LogoutDialog::LogoutDialog(int type) : OggyBase(0, 0), m_type(type), m_dialog(nullptr) {
    sub_14066d620(this, "data/msg/logout_text", 1);
    OggyBase::vf05();
}

void LogoutDialog::CallQuitMenu() {
    if (m_dialog != nullptr) {
        sub_1404e9480(m_dialog);
    }
}

void LogoutDialog::vf11(Eva::EmDrawContext* ctx) {
    if (m_dialog != nullptr) {
        m_dialog->vf11(ctx);
    }
}

void LogoutDialog::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_dialog == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        m_dialog = XG_NEW CmnDialog();
        if (m_dialog == nullptr) {
            return;
        }
        const wchar_t* text = sub_14066d170(this, g_logout_dialog_keys[m_type], 0, 0);
        m_dialog->Open(g_logout_dialog_modes[m_type], text, 0, nullptr, nullptr, 0, -1, -1);
    }
    if (!m_dialog->vf07()) {
        return;
    }
    if (m_dialog->IsDone()) {
        sub_14066d830(this, 4, m_dialog->IsOk());
        sub_14066d830(this, 1, 1);
    } else {
        m_dialog->vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
