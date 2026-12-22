#pragma once
#include "Game/Lobby/CameraManager.h"

namespace XG {
namespace Game {
namespace Lobby {

// XG::Game::Lobby::CLobbySound. Only the bank number of the characters is
// declared here.
class CLobbySound : public CSingleton<CLobbySound> {
public:
    CLobbySound();   // 0x140441140
    int GetBankE4() const;  // 0x140044390, folded with other getters of +0xe4

private:
    unsigned char m_pad08[0x128];
};
static_assert(sizeof(CLobbySound) == 0x130, "CLobbySound size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
