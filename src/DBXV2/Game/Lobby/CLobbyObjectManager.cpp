#include "Game/Lobby/CLobbyObjectManager.h"

namespace XG {
namespace Game {
namespace Lobby {

CLobbyObjectManager::CLobbyObjectManager() {
    Release();
}

void CLobbyObjectManager::SetIdByKey(int key, int id) {
    std::unordered_map<int, int>::iterator it = m_ids28.find(key);
    if (it != m_ids28.end()) {
        it->second = id;
    } else {
        m_ids28.insert(std::make_pair(key, id));
    }
}

void CLobbyObjectManager::Release() {
    m_objects.Release();
    m_ids28.clear();
}

void CLobbyObjectManager::Initialize(unsigned int capacity) {
    Release();
    m_objects.Initialize(capacity);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
