#pragma once
#include <string>
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyNpcOwnedBase {
public:
    virtual ~ILobbyNpcOwnedBase();
};

class ILobbyNpc : public ILobbyChara {
public:
    ILobbyNpc();
    virtual ~ILobbyNpc();
    virtual void vf02() override;

private:
    int m_unkbe0;                       // 0xbe0
    int m_unkbe4;                       // 0xbe4
    ILobbyNpcOwnedBase* m_unkbe8;       // 0xbe8
    ILobbyNpcOwnedBase* m_unkbf0;       // 0xbf0
    int m_unkbf8;                       // 0xbf8
    std::string m_unkc00;               // 0xc00
    std::string m_unkc20;               // 0xc20
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
