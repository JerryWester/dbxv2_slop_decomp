#pragma once
#include "Game/Battle/HudMessageObserver.h"
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game {
namespace Common { namespace Message { struct MsgData; } }
namespace Menu {

// Popup of the battle display with a heading and three entries, each with a
// button (POPUP_XVS.iggy). RTTI names OggyBaseSe and HudMessageListener as the
// parents; vtables 0x1410e34e0 and 0x1410e3578. GUESS: method and member names.
class PopupUlt : public OggyBaseSe, public Battle::HudMessageListener {
public:
    enum { kEntryNum = 3 };

    struct Entry {
        const wchar_t* text;
        int button;
    };
    struct Content {
        const Common::Message::MsgData* messages;  // of the battle display
        Entry entries[kEntryNum];  // the text of the last one is below the others
        int value38;               // slot 9 of the movie
    };
    static_assert(sizeof(Content) == 0x40, "read by Open");

    PopupUlt();                                                  // 0x140676de0
    ~PopupUlt() override;                                        // inlined in ??_G 0x140676f50
    void vf09(float elapsed) override;                           // 0x1406775c0
    void vf14(const OggyEventPrefix* event) override;            // 0x140677020
    void vf17(const OggyEventPrefix* event) override;            // 0x140677050
    void OnRequest(Battle::HudMessageRequest& request) override;  // 0x1406770b0

    void RequestClose();                // 0x140677070
    int GetSelected();                  // 0x140677080, -1: none
    int IsFinished();                   // 0x1406770a0
    void Open(const Content& content);  // 0x1406770f0

private:
    int m_selected210;
    std::wstring m_texts218[kEntryNum];
    std::wstring m_heading278;
    std::wstring m_note298;
    std::wstring m_buttons2b8[kEntryNum];  // markup
    int m_is_picked318;    // for vf09, which tells the movie
    int m_is_finished31c;
    int m_is_close_requested320;
};
static_assert(sizeof(PopupUlt) == 0x330, "end of the members at 0x324");
}}}  // namespace XG::Game::Menu
