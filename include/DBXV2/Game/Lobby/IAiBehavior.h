#pragma once
#include "XG/Heap.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;
class Command;

namespace AiConst {
// The name comes from RTTI; the names of the values are GUESSES.
enum BehaviorResultType {
    BEHAVIOR_RUNNING = 1,
    BEHAVIOR_FINISHED = 2,
};
}  // namespace AiConst

// What the AI wants a character to do. The name comes from RTTI, those of the members are GUESSES.
class AiOrderParam {
public:
    int m_type;                   // +0x00, 0: no order
    unsigned char m_pad04[0xc];
    Eva::EmVector m_position;     // +0x10
    float m_yaw;                  // +0x20, radians
    int m_action;                 // +0x24, see ILobbyChara::PlayAction
    int m_state;                  // +0x28, a LobbyCharaStateId
    int m_unk2c;                  // +0x2c
    int m_keep_height;            // +0x30, no rising and falling while walking
    unsigned char m_pad34[0xc];
    int m_slow_near;              // +0x40, change the speed near the place
    float m_near_distance;        // +0x44
    float m_near_speed;           // +0x48
    float m_near_speed_rate;      // +0x4c, added for each second
    int m_no_brake;               // +0x50, 1: stop at once at the place
    // GUESS: more follows
};

// RTTI: XG::Game::Lobby::IAiBehavior, vtable 0x14109cae0.
class IAiBehavior {
public:
    IAiBehavior() {}
    virtual ~IAiBehavior() {}  // deleting 0x140480a30
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) = 0;
    virtual int GetId() const = 0;  // GUESS: name
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
