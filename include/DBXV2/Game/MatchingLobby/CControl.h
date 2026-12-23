#pragma once
#include "Game/Lobby/CSingleton.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// XG::Game::MatchingLobby::CControl, the flow of the matching lobby. Only what the adaptors use is
// declared here; its size is not checked.
class CControl : public Lobby::CSingleton<CControl> {
public:
    CControl();  // 0x1404481f0
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
