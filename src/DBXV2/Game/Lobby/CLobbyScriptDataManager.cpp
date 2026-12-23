#include "XG/Heap.h"
#include "Game/Lobby/CLobbyScriptDataManager.h"

namespace XG {
namespace Game {
namespace Lobby {

CLobbyScriptDataManager::CLobbyScriptDataManager() {
    m_unk08 = nullptr;
    Clear();
}

CLobbyScriptDataManager::~CLobbyScriptDataManager() {
    Clear();
}

void CLobbyScriptDataManager::Clear() {
    if (m_unk08 != nullptr) {
        delete m_unk08;
        m_unk08 = nullptr;
    }
    m_map10.clear();
    m_map20.clear();
    m_map30.clear();
    m_scripts40.clear();
    m_scripts80.clear();
    m_numbers140.clear();
    m_valuesc0.clear();
    m_values100.clear();
    m_lists180.clear();
    m_umap1c0.clear();
}

const LobbyScriptData* CLobbyScriptDataManager::sub_14042d170(int id) {
    auto it = m_scripts80.find(id);
    return it != m_scripts80.end() ? &it->second : nullptr;
}

const LobbyScriptData* CLobbyScriptDataManager::sub_14042d240(int id) {
    auto it = m_scripts40.find(id);
    return it != m_scripts40.end() ? &it->second : nullptr;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
