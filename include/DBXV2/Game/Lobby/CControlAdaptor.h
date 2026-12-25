#pragma once
#include <string>

#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace MatchingLobby {
class CControl;
}

namespace Lobby {

class CControl;

// Hands questions on to the CControl of the lobby or of the matching lobby, whichever runs.
// RTTI: XG::Game::Lobby::CControlAdaptor, vtable 0x141082008. GUESS: the names of the methods. The other
// methods up to 0x1403b2670 are not declared.
class CControlAdaptor : public CSingleton<CControlAdaptor> {
public:
    CControlAdaptor();     // 0x1403b0ae0
    // The destructor is implicit: 0x1403b0af0 (deleting) is the one of CSingleton.

    static void RecreateControl();          // 0x1403b0c40
    static void RecreateMatchingControl();  // 0x1403b0cc0
    static CControl* GetControl();                         // 0x1403b0ed0
    static MatchingLobby::CControl* GetMatchingControl();  // 0x1403b0f20

    int sub_1403b0f70();            // 0x1403b0f70, +0x48 of the CControl of the lobby
    void sub_1403b1030();           // 0x1403b1030, nothing in the matching lobby
    int sub_1403b1270();            // 0x1403b1270
    int sub_1403b1400();            // 0x1403b1400, 0 in the matching lobby
    int sub_1403b14c0();            // 0x1403b14c0, 0 in the matching lobby
    void sub_1403b1b30(int arg);    // 0x1403b1b30
    int sub_1403b1cc0(int arg);     // 0x1403b1cc0
    void sub_1403b20c0(const std::string& name);  // 0x1403b20c0
    int sub_1403b2190(int arg);     // 0x1403b2190
    void sub_1403b24d0(int arg);    // 0x1403b24d0
};
static_assert(sizeof(CControlAdaptor) == 0x8, "CControlAdaptor size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
