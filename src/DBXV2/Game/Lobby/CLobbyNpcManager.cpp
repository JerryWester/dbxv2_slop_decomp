#include "XG/Heap.h"
#include "Game/Lobby/CLobbyNpcManager.h"

#include "Game/Lobby/CMapAdaptor.h"

namespace XG {
namespace Game {
namespace Lobby {

CLobbyNpcManager::CLobbyNpcManager() {}

int CLobbyNpcManager::Create(const int& id, const int& mapId, const Eva::EmVector& position, int arg4, int arg5,
                             int arg6) {
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    CLobbyNpc* npc = XG_NEW CLobbyNpc();
    const int index = sub_140497950(npc);
    if (index != -1) {
        const int npcMap = mapId;
        const int isCurrentMap = map->sub_1403b2b70() == npcMap;
        npc->Create(npcMap, id, isCurrentMap, arg4, arg5, arg6);
        Eva::EmVector place = position;
        if (npc->m_follow608 != nullptr) {
            place.y += 0.1f;
        }
        npc->sub_14048c1c0(place);
        npc->sub_1404ab0b0(&place);
        npc->vf24(place);
        return index;
    }
    if (npc != nullptr) {
        delete npc;
    }
    return -1;
}

void CLobbyNpcManager::Remove(unsigned int id) {
    ILobbyChara* chara = GetChara(id);
    ILobbyCharaManager::Remove(id);
    if (chara != nullptr) {
        delete chara;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
