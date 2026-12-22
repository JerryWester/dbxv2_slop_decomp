#pragma once
#include <functional>
#include "XG/Heap.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

class ILobbyChara;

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

// Lets an AI character play one action: move to its place, turn, play it and wait for its end.
// RTTI: XG::Game::Lobby::AIBehaviorAction, vtable 0x14109cb00.
class AIBehaviorAction : public IAiBehavior {
public:
    AIBehaviorAction();                 // 0x140480950
    // The destructor is implicit: 0x1404809c0 (deleting) does not set the vtable again.
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) override;  // 0x140480a70
    virtual int GetId() const override;  // 0x140088800 (shared body, 2)

private:
    // The steps; GUESS: names.
    AiConst::BehaviorResultType Start(float elapsed, const AiOrderParam& order, ILobbyChara* chara);       // 0x140480ba0
    AiConst::BehaviorResultType WaitAction(float elapsed, const AiOrderParam& order, ILobbyChara* chara);  // 0x140480d90
    AiConst::BehaviorResultType Teleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara);    // 0x140480de0
    AiConst::BehaviorResultType Arrive(float elapsed, const AiOrderParam& order, ILobbyChara* chara);      // 0x140480f10

    typedef std::function<AiConst::BehaviorResultType(float, const AiOrderParam&, ILobbyChara*)> Step;

    void* m_unk08;  // +0x08
    Step m_step;    // +0x10
};

static_assert(sizeof(AIBehaviorAction) == 0x50, "AIBehaviorAction size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
