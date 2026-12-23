#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Menu {
class CSLobbyHudAnnounce;
class CSTutorialList;
class Tutorial;
}

namespace Lobby {

// RTTI, vtable 0x141097620. The help screens of the lobby: one page, the list
// of all pages, or an announcement. GUESS: all member and method names.
class CLobbyTutorial : public CSingleton<CLobbyTutorial> {
public:
    CLobbyTutorial();  // 0x140446450
    virtual ~CLobbyTutorial();

    void OpenPage(const int& id);                                   // 0x140446560
    void OpenList();                                                // 0x1404465e0
    void OpenAnnounce(const wchar_t* text, float time);             // 0x140446640
    void Draw(Eva::EmDrawContext* context);                         // 0x1404466e0
    int IsOpen() const;                                             // 0x140446710
    int IsAnnounceHeld() const;                                     // 0x140446740
    void Update(const float& elapsed);                              // 0x140446770
    int GetId() const;                                              // 0x1404468e0

private:
    enum { kIdList = -1, kIdAnnounce = -2 };

    int m_is_done;
    int m_id;                              // +0x0c, a page or one of the two above
    Menu::Tutorial* m_page;                // +0x10
    Menu::CSTutorialList* m_list;          // +0x18
    Menu::CSLobbyHudAnnounce* m_announce;  // +0x20
    float m_hold_time;                     // +0x28, seconds the button has to be held
    float m_held;                          // +0x2c
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
