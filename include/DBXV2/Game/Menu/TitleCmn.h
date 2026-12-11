#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// External menu cleanup run before Menu::OggyBase destruction (also used to
// close the title when SetTitle gets a hide id).
void sub_14066dbd0(OggyBase* self);

// GUESS: name. Argument record of SetValueAndTitle (0x140697120).
struct TitleCmnParam {
    int value;     // UI slot 0
    int title_id;  // see TitleCmn::ApplyTitle
};

// Common menu title bar (CMNTITLE.iggy, or CMNTITLE_BATTLE.iggy). RTTI names
// Menu::OggyBase as the only parent; owners allocate 0x1f0 bytes, construct it
// and call Load. GUESS: method and member names.
class TitleCmn : public OggyBase {
public:
    TitleCmn(int manual_open, int battle);  // 0x140696e40
    ~TitleCmn() override {                  // inlined in ??_G 0x140696ec0
        sub_14066dbd0(this);
        m_loaded1e0 = 0;
    }
    void vf09(float elapsed) override;      // 0x140697280

    void Open();                                    // 0x140696f20
    void Load();                                    // 0x140696f70
    void SetTitle(int title_id);                    // 0x140697030
    void SetTitleEnd();                             // 0x1406970e0
    void SetTitleHide();                            // 0x140697100
    void SetValueAndTitle(const TitleCmnParam* param);  // 0x140697120
    void SetValueAndTitle(int value, int title_id);     // 0x1406971d0

private:
    // Load's body; vf09 contains the same sequence inline.
    void LoadResources();
    // Title ids: -1 End, -2 Hide, -3 Invalid, 0..0xa5 message keys; any other
    // id (and 0xa7) clears the title.
    void ApplyTitle(int title_id);

public:
    unsigned char m_unknown1d8[8];
    int m_loaded1e0;   // +0x1e0, set once the UI files are requested
    int m_manual1e4;   // +0x1e4, nonzero: owner opens the title itself
    int m_battle1e8;   // +0x1e8, nonzero: battle variant of the movie
};
static_assert(sizeof(TitleCmn) == 0x1f0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
