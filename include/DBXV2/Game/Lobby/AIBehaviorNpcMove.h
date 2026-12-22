#pragma once
#include <functional>
#include "Game/Lobby/IAiBehavior.h"

namespace XG {
namespace Game {
namespace Lobby {

// Moves an NPC of the lobby; a smaller AIBehaviorMove without its own teleport steps.
// RTTI: XG::Game::Lobby::AIBehaviorNpcMove, vtable 0x14109ccf8. Method and member names are GUESSES.
class AIBehaviorNpcMove : public IAiBehavior {
public:
    AIBehaviorNpcMove();                 // 0x140482490
    // The destructor is implicit: 0x140482510 (deleting) does not set the vtable again.
    virtual AiConst::BehaviorResultType Update(float elapsed, const AiOrderParam& order, ILobbyChara* chara) override;  // 0x140482580
    virtual int GetId() const override;  // 0x14001fa10 (shared body, 1)

private:
    // As in AIBehaviorMove.
    struct Jump {
        Jump() : m_started(0), m_state(-1) {}

        int m_started;  // +0x00
        int m_state;    // +0x04, -1: none
    };

    void Stop(ILobbyChara* chara);  // 0x140481500 (shared body, AIBehaviorMove::Stop)

    AiConst::BehaviorResultType Move(float elapsed, const AiOrderParam& order, ILobbyChara* chara, Command* command);  // 0x140482650

    typedef std::function<AiConst::BehaviorResultType(float, const AiOrderParam&, ILobbyChara*, Command*)> Step;

    int m_unk08;        // +0x08
    Jump m_jump;        // +0x0c
    float m_move_time;  // +0x14
    float m_near_time;  // +0x18
    Step m_step;        // +0x20
    int m_last_state;   // +0x60, the state asked for in the last frame, -1: none
};

static_assert(sizeof(AIBehaviorNpcMove) == 0x68, "AIBehaviorNpcMove size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
