#include "Game/Lobby/CMain.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

ILobby::~ILobby() {}

// Replaces the lobby object with a new one.
void ILobby::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW Lobby::CMain();
}

void ILobby::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

ILobby* ILobby::GetInstance() {
    if (s_instance == nullptr) {
        s_instance = XG_NEW Lobby::CMain();
    }
    return s_instance;
}

}  // namespace Game
}  // namespace XG
