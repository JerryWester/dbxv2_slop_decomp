#pragma once
#include "Game/Menu/CmnDialog.h"

namespace XG { namespace Game { namespace Menu {
// Dialog with the legal notice for purchased currency. RTTI names CmnDialog as
// the only direct base. Owners allocate 0x3d0 bytes.
class LawDialog : public CmnDialog {
public:
    LawDialog();  // 0x140556a10
    ~LawDialog() override;

private:
    unsigned char m_opaque3a0[0x30];
};
static_assert(sizeof(LawDialog) == 0x3d0, "observed dialog allocation");
}}}  // namespace XG::Game::Menu
