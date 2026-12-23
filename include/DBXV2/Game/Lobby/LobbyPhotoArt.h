#pragma once
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::LobbyPhotoArt.
class LobbyPhotoArt : public CSingleton<LobbyPhotoArt> {
public:
    LobbyPhotoArt();       // 0x14040d0a0
    int sub_1402b53c0();   // 0x1402b53c0 (folded) +0x20 GUESS: whether the menu is open
    int sub_14040da40();   // 0x14040da40, not reviewed

    unsigned char m_pad08[0x180];
};
static_assert(sizeof(LobbyPhotoArt) == 0x188, "LobbyPhotoArt size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
