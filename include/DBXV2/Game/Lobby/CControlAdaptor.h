#pragma once
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CControlAdaptor, vtable 0x141082008. Only what the character
// states use is declared here.
class CControlAdaptor : public CSingleton<CControlAdaptor> {
public:
    CControlAdaptor();     // 0x1403b0ae0
    int sub_1403b0f70();   // 0x1403b0f70, +0x48 of the CControl of the lobby
    int sub_1403b1270();   // 0x1403b1270
    int sub_1403b14c0();   // 0x1403b14c0
};
static_assert(sizeof(CControlAdaptor) == 0x8, "CControlAdaptor size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
