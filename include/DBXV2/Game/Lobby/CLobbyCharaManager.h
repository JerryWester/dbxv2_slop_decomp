#pragma once
#include "Game/Lobby/CSingleton.h"
#include "Game/Lobby/ILobbyCharaManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// RTTI: the characters of the lobby. Adds nothing to its bases that is known.
// ILobbyChara.cpp has a declaration of its own.
class CLobbyCharaManager : public ILobbyCharaManager, public CSingleton<CLobbyCharaManager> {
};
static_assert(sizeof(CLobbyCharaManager) == 0x558, "CLobbyCharaManager");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
