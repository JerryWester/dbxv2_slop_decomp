#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Voice-setting popup of the friendship menu (POPUP_VOICE.iggy,
// cb_friendship_text). RTTI names Menu::OggyBaseSe as the only parent; the
// owner sub_1404e6e70 allocates 0x200 bytes and constructs it. Own virtuals:
// ??_G, vf09, vf11 (folded, 0x140462950), vf13 and vf17.
// GUESS: method and member names; the three choices
// map to save-data values 1, 2 and 0.
class PopupVoice : public OggyBaseSe {
public:
    PopupVoice();                       // 0x14058ead0
    ~PopupVoice() override {            // inlined in ??_G 0x14058ebc0
        Common::OggyBase::vf04();
    }
    void vf09(float elapsed) override;  // 0x14058ecf0
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix* event) override;               // 0x14058ec10
    void vf17(const OggyEventPrefix* event) override;  // 0x14058ec90

    int HasSelection();  // 0x14058ecc0
    int IsBusy();        // 0x14058ecd0

    int m_current1f0;   // +0x1f0, choice shown when the popup opened
    int m_selected1f4;  // +0x1f4, choice picked by the movie, -1 = none
    unsigned char m_unknown1f8[8];
};
static_assert(sizeof(PopupVoice) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
