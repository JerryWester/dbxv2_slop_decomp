#pragma once
#include "XG/MapNode.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: name. The Havok object that moves the body of a character or of a
// lobby object; opaque but for what is used.
struct LobbyPhysProxy {
    void SetMaxSlope(const float& cosine) { m_unk40 = cosine; }

    unsigned char m_unknown00[0x10];
    MapBodyId m_body;          // +0x10
    unsigned char m_unknown14[0xc];
    MapPhysicsWorld* m_world;  // +0x20
    unsigned char m_unknown28[0x18];
    float m_unk40;             // +0x40 the cosine of the steepest slope
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
