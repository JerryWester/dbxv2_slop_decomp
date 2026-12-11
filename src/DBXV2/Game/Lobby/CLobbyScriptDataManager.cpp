#include "XG/Heap.h"
#include "Game/Lobby/CLobbyScriptDataManager.h"

namespace XG {
namespace Game {
namespace Lobby {

void sub_14042cf90(CLobbyScriptDataManager* self);

CLobbyScriptDataManager::CLobbyScriptDataManager() {
    m_unk08 = nullptr;
    sub_14042cf90(this);
}

CLobbyScriptDataManager::~CLobbyScriptDataManager() {
    sub_14042cf90(this);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
