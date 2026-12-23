#include "Game/Lobby/CPhysicsManager.h"

namespace XG {
namespace Game {
namespace Lobby {

CPhysicsManager::CPhysicsManager() {
    Release();
}

void CPhysicsManager::Initialize(unsigned int capacity) {
    Release();
    m_bodies.Initialize(capacity);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
