#include "Game/MatchingLobby/INetworkEvent.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

INetworkEvent::INetworkEvent() : m_monitor08(0) {
    m_received34 = 0;
    m_unknown38 = 0;
    m_sequence30 = 0;
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
