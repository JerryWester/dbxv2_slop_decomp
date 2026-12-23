#pragma once
// What the lobby gives to the physics library to hear of contacts (RTTI: both classes). The base
// classes belong to the library: only their slots are declared, with neutral names, and what comes
// with a call only as far as our functions read it.
#include "XG/MapBreakOffModifier.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

// GUESS: name. The part of a character's own body in a contact.
struct LobbyContactProxy {
    unsigned char m_unknown00[0x10];
    MapBodyId m_body;  // +0x10
};

// GUESS: name.
struct LobbyContactPoint {
    float m_place[4];  // +0x00
    unsigned char m_unknown10[0x10];
    MapBodyId m_body;  // +0x20 what was touched
};

// GUESS: name. What the solver takes over for one pair of bodies.
struct LobbyContactMass {
    unsigned char m_unknown00[0xd0];
    MapVector4 m_scale_a;  // +0xd0 GUESS: factors of the inverse mass, 0 makes a body immovable
    MapVector4 m_scale_b;  // +0xe0
};

// The character that a body of the lobby belongs to, or null.
ILobbyChara* sub_1404b55d0(const MapPhysicsWorld* world, const MapBodyId& body);  // 0x1404b55d0

// Notes where a character touches the map on its ride or while it may only walk.
class CharContactListener {
public:
    virtual void vf00();
    virtual ~CharContactListener();  // 0x1404b34c0 (deleting)
    virtual void vf02();
    virtual int vf03(const LobbyContactProxy& proxy, const LobbyContactPoint& point);  // 0x1404b54e0
};

// Decides which of two characters gives way when they touch.
class CustomMassModifier {
public:
    virtual ~CustomMassModifier();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03(MapSimulationContext& context, void* shared, const MapCollisionBody& body_a,
                      const MapCollisionBody& body_b, LobbyContactMass& mass);  // 0x1404b5690
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
