#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
class CmnDialog;
class CSDetailWindow;
struct LoginBonusTextState;

// GUESS: name. View of the window at +0x240 of the lists; its class and the
// place where it is created are not known here.
class PartnerCustomizeListWindow : public OggyBaseSe {
public:
    enum { kMode2 = 2 };  // has another question

    ~PartnerCustomizeListWindow() override;

    unsigned char m_unknown1f0[0x1c];
    int m_mode20c;
};

// Common base of the lists of skills, status values and talismans with which a
// partner is customized. RTTI names OggyBaseSe as the only parent; vtable
// 0x1410dbae0. GUESS: method and member names.
class PartnerCustomizeList : public OggyBaseSe {
public:
    PartnerCustomizeList();                 // 0x14063da90: not read
    ~PartnerCustomizeList() override;       // 0x14063dbd0, ??_G 0x14063dca0
    void vf09(float elapsed) override = 0;  // 0x14063dd90, the derived lists call it

    // These answer 1 when they have done their work.
    int OpenError();              // 0x14063df60, replaces an open dialog
    int OpenMessage(int message); // 0x14063e000
    int OpenQuestion();           // 0x14063e0b0
    int CloseDialog();            // 0x14063e1b0, waits until the dialog is closed
    int IsNotifierIdle();         // 0x14063e220

protected:
    std::vector<std::wstring> m_texts1f0;
    unsigned char m_unknown208[0x10];
    LoginBonusTextState* m_text218;  // borrowed, for the detail window
    unsigned char m_unknown220[8];
    CSDetailWindow* m_detail228;
    CmnDialog* m_dialog230;
    OggyBase* m_window238;           // the class is not known here
    PartnerCustomizeListWindow* m_window240;
    unsigned char m_unknown248[8];
    int m_keyboard_kind250;          // see KeyboardLayout::UpdateIcons
};
static_assert(sizeof(PartnerCustomizeList) == 0x260, "RTTI: next base of the derived lists");
}}}  // namespace XG::Game::Menu
