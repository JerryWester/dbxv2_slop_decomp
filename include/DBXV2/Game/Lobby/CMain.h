#pragma once
#include "Game/MatchingLobby/CMain.h"

namespace XG {
namespace Game {
namespace Lobby {

class LobbyMainBase1 : public MatchingLobby::CMainBase0 {
public:
    virtual ~LobbyMainBase1() {}

private:
    unsigned char m_pad08[0x38];  // total 0x40
};

class LobbyMainBase2 {
public:
    virtual ~LobbyMainBase2();  // sub_1403c2a20
};

class CMain : public LobbyMainBase1, public LobbyMainBase2 {
public:
    virtual ~CMain();

private:
    int m_initialized;                             // +0x48
    int m_pad4c;                                   // +0x4c
    int m_unk50;                                   // +0x50
    int m_pad54;                                   // +0x54
    MatchingLobby::CMainPoly* m_obj58;             // +0x58
    Common::GrassActionResourceLoader m_grass;     // +0x60
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
