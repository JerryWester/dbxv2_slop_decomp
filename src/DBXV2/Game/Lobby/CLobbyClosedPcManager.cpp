#include "XG/Heap.h"
#include "Game/Lobby/CLobbyClosedPcManager.h"

namespace XG {
namespace Game {
namespace Lobby {

CLobbyClosedPcManager::CLobbyClosedPcManager() {}

int CLobbyClosedPcManager::FindIdByOwner(const unsigned __int64& owner) {
    int result = -1;
    for (unsigned int i = 0; i < GetCount(); ++i) {
        int id = GetId(i);
        if (owner == *static_cast<ClosedPc*>(GetChara(id))->GetOwner()) {
            result = id;
            break;
        }
    }
    return result;
}

void CLobbyClosedPcManager::Remove(unsigned int id) {
    ClosedPc* chara = static_cast<ClosedPc*>(GetChara(id));
    ILobbyCharaManager::Remove(id);
    chara->Release();
    if (chara != nullptr) {
        delete chara;
    }
}

void CLobbyClosedPcManager::Clear() {
    while (GetCount() != 0) {
        Remove(GetId(0));
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
