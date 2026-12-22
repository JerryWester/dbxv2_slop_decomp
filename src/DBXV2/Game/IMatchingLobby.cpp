#include "Game/MatchingLobby/CMain.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

IMatchingLobby::~IMatchingLobby() {}

// Replaces the lobby object with a new one.
void IMatchingLobby::Create() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
    s_instance = XG_NEW MatchingLobby::CMain();
}

void IMatchingLobby::Destroy() {
    if (s_instance != nullptr) {
        delete s_instance;
        s_instance = nullptr;
    }
}

IMatchingLobby* IMatchingLobby::GetInstance() {
    if (s_instance == nullptr) {
        s_instance = XG_NEW MatchingLobby::CMain();
    }
    return s_instance;
}

}  // namespace Game
}  // namespace XG
