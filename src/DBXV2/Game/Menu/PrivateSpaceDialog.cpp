#include "XG/Heap.h"
#include "Game/Menu/PrivateSpaceDialog.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(PrivateSpaceDialog, m_type) == 0x1e0, "private space type");
static_assert(offsetof(PrivateSpaceDialog, m_dialog) == 0x1e8, "private space dialog");

// GUESS: helper/global names. Bodies and storage stay external.
void sub_14066d620(OggyBase* self, const char* path, int flags);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);

extern const wchar_t* g_private_space_dialog_keys[2];  // dat_1414bc9b0: KAM_STR_00_003, KAM_STR_00_004
extern const int g_private_space_dialog_modes[2];      // dat_1410c4870: 1, 1

PrivateSpaceDialog::PrivateSpaceDialog(int type) : OggyBase(0, 0), m_type(type), m_dialog(nullptr) {
    sub_14066d620(this, "data/msg/private_space_text", 1);
    OggyBase::vf05();
}

void PrivateSpaceDialog::vf09(float elapsed) {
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
        const wchar_t* text = sub_14066d170(this, g_private_space_dialog_keys[m_type], 0, 0);
        m_dialog->Open(g_private_space_dialog_modes[m_type], text, 0, nullptr, nullptr, 0, -1, -1);
    }
    if (!m_dialog->vf07()) {
        return;
    }
    if (m_dialog->IsSuspended()) {
        sub_14066d830(this, 4, m_dialog->GetMenuFlag2());
        sub_14066d830(this, 1, 1);
    } else {
        m_dialog->vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
