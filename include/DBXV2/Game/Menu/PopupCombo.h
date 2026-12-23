#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Common { namespace Message { struct MsgData; }}}}

namespace XG { namespace Game { namespace Menu {
// Popup of the battle with four texts and two buttons, and a button guide of
// its own. RTTI names OggyBaseSe as the only parent; vtable 0x1410c2f00.
// GUESS: method and member names.
class PopupCombo : public OggyBaseSe {
public:
    PopupCombo();                                // 0x14058c9a0
    ~PopupCombo() override;                      // inlined in ??_G 0x14058ca90
    void vf09(float elapsed) override;           // 0x14058cf00
    void vf11(Eva::EmDrawContext* context) override;  // 0x14058cb20

    // The second and the third argument are not used; value goes to the movie.
    void SetTexts(const Common::Message::MsgData* messages, int unused2, int unused3, int value);  // 0x14058cb70

private:
    enum { kTextButton1 = 4, kTextButton2 = 5, kTextNum = 6 };

    std::wstring m_texts1f0[kTextNum];
    ButtonGuide* m_guide2b0;
};
static_assert(sizeof(PopupCombo) == 0x2c0, "rounded size after the guide");
}}}  // namespace XG::Game::Menu
