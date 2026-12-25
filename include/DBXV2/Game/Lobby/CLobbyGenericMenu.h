#pragma once
#include "Game/Lobby/CSingleton.h"
#include "Game/Menu/OggyBase.h"
#include <string>

namespace XG { namespace Game { namespace Lobby {

// Owner of the one menu that the lobby script has opened. RTTI names
// CSingleton<CLobbyGenericMenu> as the only parent; vtable 0x141088e88. Six
// more methods open other menus or dialogs (0x1403f0ff0, 0x1403f1040,
// 0x1403f10a0, 0x1403f1190, 0x1403f12c0, 0x1403f1360); they are not read.
// GUESS: method, member and enum names.
class CLobbyGenericMenu : public CSingleton<CLobbyGenericMenu> {
public:
    enum Result {
        kResultNone = 0,
        kResultFlag2 = 1,   // the menu ended with its flag 2 set
        kResultClosed = 2,  // the menu ended without it
    };

    CLobbyGenericMenu();            // 0x1403f0e70
    ~CLobbyGenericMenu() override;  // inlined in ??_G 0x1403f0ef0

    void OpenChapter(int kind, const wchar_t* text);  // 0x1403f0f70
    void OpenOnlineScenario(int value);               // 0x1403f1240
    void Draw(Eva::EmDrawContext* context);           // 0x1403f13e0
    std::string& GetText();                           // 0x1403f1400
    int IsFinished();                                 // 0x1403f1410
    int HasMenu();                                    // 0x1403f1420
    void Close();                                     // 0x1403f1430
    void Update(float elapsed);                       // 0x1403f1460

private:
    int m_result08;
    Menu::OggyBase* m_menu10;  // owned
    std::string m_text18;
    std::string m_text38;
};
static_assert(sizeof(CLobbyGenericMenu) == 0x58, "end of the members");
}}}  // namespace XG::Game::Lobby
