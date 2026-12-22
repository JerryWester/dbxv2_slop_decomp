#pragma once
#include <functional>
#include "Game/Lobby/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Lobby {

// Moves an AI character to the place of its order through the input of its Command: walking, dashing, jumping,
// flying or riding. It teleports when it takes too long.
// RTTI: XG::Game::Lobby::AIBehaviorMove, vtable 0x14109cbf8. Method and member names are GUESSES.
class AIBehaviorMove : public IAiBehavior {
public:
    AIBehaviorMove();                    // 0x140481150
    // The destructor is implicit: 0x1404811e0 (deleting) does not set the vtable again.
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) override;  // 0x140481250
    virtual int GetId() const override;  // 0x14001fa10 (shared body, 1)

private:
    // The jump or landing that an order asks for.
    struct Jump {
        Jump() : m_started(0), m_state(-1) {}

        int m_started;  // +0x00
        int m_state;    // +0x04, -1: none
    };

    void Stop(ILobbyChara* chara);        // 0x140481500
    void ReleaseInput(Command* command);  // 0x1404815a0

    // The steps.
    AiConst::BehaviorResultType Move(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command);           // 0x140481650
    AiConst::BehaviorResultType Brake(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command);          // 0x1404815f0
    AiConst::BehaviorResultType StartTeleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command);  // 0x1404821d0
    AiConst::BehaviorResultType WaitTeleport(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command);   // 0x1404822e0

    typedef std::function<AiConst::BehaviorResultType(float, const AiOrderParam&, ILobbyChara*, Command*)> Step;

    int m_unk08;            // +0x08
    Jump m_jump;            // +0x0c
    float m_move_time;      // +0x14, seconds since the start
    float m_near_time;      // +0x18, seconds near the place
    float m_step_time;      // +0x1c, seconds in Brake or StartTeleport
    float m_unk20;          // +0x20
    Step m_step;            // +0x28
    int m_teleporting;      // +0x68
    int m_last_state;       // +0x6c, the state asked for in the last frame, -1: none
};

static_assert(sizeof(AIBehaviorMove) == 0x70, "AIBehaviorMove size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
