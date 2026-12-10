#include "XG/Heap.h"
#include "Game/Lobby/ILobbyNpc.h"

namespace XG {
namespace Game {
namespace Lobby {

ILobbyNpc::ILobbyNpc() {
    m_unkbe0 = 6;
    m_unkbe4 = 10;
    m_unkbe8 = nullptr;
    m_unkbf0 = nullptr;
    m_unkbf8 = -1;
    m_unkc00.clear();
}

ILobbyNpc::~ILobbyNpc() {
    if (m_unkbf0) {
        delete m_unkbf0;
        m_unkbf0 = nullptr;
    }
    if (m_unkbe8) {
        delete m_unkbe8;
        m_unkbe8 = nullptr;
    }
    ILobbyChara::vf19();
}

void ILobbyNpc::vf02() {
    if (m_unkbf0) {
        delete m_unkbf0;
        m_unkbf0 = nullptr;
    }
    if (m_unkbe8) {
        delete m_unkbe8;
        m_unkbe8 = nullptr;
    }
    ILobbyChara::vf19();
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
