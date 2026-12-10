#include "Game/Lobby/ILobbyCharaManager.h"

namespace XG {
namespace Game {
namespace Lobby {

ILobbyCharaManager::~ILobbyCharaManager() {
    m_unk470 = 0;
    m_unk478 = 0;
    m_unk480 = 0;
    vf03();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
