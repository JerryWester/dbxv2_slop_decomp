#pragma once
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: name. One step of the root motion of an action, given to
// ILobbyChara 0x14048a490: Battle::BacType02Movement with a constructor.
struct LobbyMoveStep {
    LobbyMoveStep() {}

    Battle::BacItemHeader m_hdr;
    unsigned int m_flags08;  // LobbyMoveKind and others
    float m_velX0c;          // scaled by the speed of the state
    float m_velY10;
    float m_velZ14;
    float m_accelX18;
    float m_accelY1c;
    float m_accelZ20;
};
static_assert(sizeof(LobbyMoveStep) == sizeof(Battle::BacType02Movement), "LobbyMoveStep size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
