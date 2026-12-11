#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: name. Argument record of SetValueAndTitle (0x1408a6fb0).
struct TtlMenuCommonTitleParam {
    int value;     // UI slot 0
    int title_id;  // see TtlMenuCommonTitle::GetTitleText
};

// Title bar of the TTL menus (CMNTITLE_TTL.iggy). RTTI names Menu::OggyBase
// as the only parent; owners allocate 0x1e0 bytes. GUESS: method names.
class TtlMenuCommonTitle : public OggyBase {
public:
    TtlMenuCommonTitle();                    // 0x1408a6e80
    ~TtlMenuCommonTitle() override {}        // inlined in ??_G 0x1408a6f40
    void vf09(float elapsed) override;       // 0x1408a7030

    void SetTitleEnd();                                    // 0x1408a6f90
    void SetValueAndTitle(const TtlMenuCommonTitleParam* param);  // 0x1408a6fb0
    void SetValueAndTitle(int value, int title_id);              // 0x1408a6ff0
    // Title ids: -1 End, -2 Hide, -3 Invalid, 0..0x1f message keys (0x14 is
    // resolved through sub_140668d10); others give an empty string.
    const wchar_t* GetTitleText(int title_id);                   // 0x1408a7090

private:
    unsigned char m_unknown1d8[0x08];
};
static_assert(sizeof(TtlMenuCommonTitle) == 0x1e0, "observed title allocation");
}}}  // namespace XG::Game::Menu
