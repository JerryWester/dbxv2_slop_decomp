#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CControl, the flow of the lobby. Only what the adaptors use is declared here.
class CControl : public CSingleton<CControl> {
public:
    CControl();  // 0x1403d1a40

private:
    unsigned char m_pad008[0x708];
};
static_assert(sizeof(CControl) == 0x710, "allocation size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
