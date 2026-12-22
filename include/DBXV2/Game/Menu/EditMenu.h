#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class CmnDialog;
class EditChara;
struct EditMenuAvatar;

// Entry menu of the avatar editor (data/msg/avatar_text): opens the editor for
// the appearance or for the other settings of the character. GUESS: method,
// member and enumerator names.
class EditMenu : public OggyBaseSe {
public:
    // Constructor argument: negative = the player's own avatar.
    EditMenu(int figure, int is_copy);              // 0x1405048a0, reads the save
    ~EditMenu() override;                           // inlined in ??_G 0x140504b30
    void vf09(float elapsed) override;              // 0x140504f50, reads the save
    void vf11(Eva::EmDrawContext* ctx) override;    // 0x140504ef0
    void vf14(const OggyEventPrefix* event) override;  // 0x140504d40
    void vf15(const OggyEventPrefix* event) override;  // 0x140504c80
    void vf17(const OggyEventPrefix* event) override;  // 0x140504dc0

private:
    enum Mode {
        kModeOwn = 0,
        kModeOther = 1,
        kModeCopy = 2,  // edits the data at +0x240
    };
    // First argument of EditChara.
    enum EditKind {
        kEditOwn = 1,
        kEditOwnSecond = 2,
        kEditOther = 5,
        kEditOtherSecond = 6,
        kEditCopy = 8,
    };

    void sub_1405054b0(int item);  // opens the dialog of an item, reads the save
    void ShowBackground();         // 0x140505690
    void RefreshFigure();          // 0x140505a00
    void sub_140505cf0();          // reads the save
    void sub_140505de0();          // reads the save

    int m_mode1f0;                 // Mode
    int m_value1f4;                // 6
    std::string m_name1f8;
    int m_figure218;               // number of the figure of the menu service
    int m_value21c;
    int m_value220;
    ButtonGuide* m_guide228;
    EditChara* m_edit230;
    CmnDialog* m_dialog238;
    unsigned char m_avatar240[8];  // start of an EditMenuAvatar; its size is not known
};
}}}  // namespace XG::Game::Menu
