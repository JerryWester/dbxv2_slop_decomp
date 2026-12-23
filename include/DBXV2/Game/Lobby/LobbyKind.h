#pragma once
#include "Game/Lobby/CControl.h"
#include "Game/MatchingLobby/CControl.h"

namespace XG {
namespace Game {
namespace Lobby {

enum LobbyKind {
    LOBBY_MAIN = 0,
    LOBBY_MATCHING = 1,
};

// The lobby that runs; the matching lobby only counts while the main one has no control.
inline int GetLobbyKind() {
    if (CControl::HasInstance()) {
        return LOBBY_MAIN;
    }
    return MatchingLobby::CControl::HasInstance();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
