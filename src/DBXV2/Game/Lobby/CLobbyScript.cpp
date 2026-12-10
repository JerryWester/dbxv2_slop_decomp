#include "Game/Lobby/CLobbyScript.h"

namespace XG {
namespace Game {
namespace Lobby {

CLobbyScript::~CLobbyScript() {
    if (m_script_id >= 0) {
        LobbyScriptDataMgrRef* mgr = m_data_mgr;
        if (mgr != nullptr) {
            std::unordered_map<int, LobbyScriptRefEntry>* ref_map = mgr->GetRefMap();
            mgr->m_monitor.Lock();
            int key = m_script_id;
            std::unordered_map<int, LobbyScriptRefEntry>::iterator it = ref_map->find(key);
            if (it != ref_map->end()) {
                --it->second.ref_count;
                if (it->second.ref_count <= 0) {
                    ref_map->erase(it);
                }
            }
            mgr->m_monitor.Unlock();
        }
    }
    Finalize();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
