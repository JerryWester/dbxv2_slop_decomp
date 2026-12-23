#pragma once
#include "Game/Common/Chat/ScrollView.h"
#include "Game/Common/Chat/View.h"
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Lobby {

// The two windows with the text log of the lobby: the short one fades over the lobby, the other one can
// be scrolled. RTTI: XG::Game::Lobby::CLobbyTextLogView, vtable 0x141097530. GUESS: the names of the
// methods and members. The functions that put lines into the log are not reviewed.
class CLobbyTextLogView : public CSingleton<CLobbyTextLogView> {
public:
    CLobbyTextLogView();           // 0x140445550
    virtual ~CLobbyTextLogView();  // expanded in the deleting destructor 0x1404455b0

    void Draw(Eva::EmDrawContext* context);  // 0x140445f50
    int IsScrollViewClosed() const;          // 0x140446010
    int IsViewOpened() const;                // 0x140446020
    int IsScrollViewOpened() const;          // 0x140446040
    static void ShowView();                  // 0x140446060 after a new line
    void CloseView();                        // 0x1404460d0
    void CloseScrollView();                  // 0x1404460e0
    void OpenScrollView();                   // 0x1404460f0
    void SetViewVisible(const int& visible);        // 0x140446100
    void SetScrollViewVisible(const int& visible);  // 0x140446110

    void OpenView() {
        if (m_view08 != nullptr) {
            m_view08->Open();
        }
    }
    void ResetIdleTime() { m_unk20 = 0; }

private:
    Common::Chat::View* m_view08;
    Common::Chat::ScrollView* m_scrollView10;
    int m_viewVisible18;
    int m_scrollViewVisible1c;
    int m_unk20;  // GUESS: the time since the last line, set to 0 by ShowView
};
static_assert(sizeof(CLobbyTextLogView) == 0x28, "CLobbyTextLogView size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
